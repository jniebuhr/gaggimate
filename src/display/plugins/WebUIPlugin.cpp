#include "WebUIPlugin.h"
#include <DNSServer.h>
#include <LittleFS.h>
#include <SD_MMC.h>
#include <algorithm>
#include <display/core/Controller.h>
#include <display/core/MachineProfileStore.h>
#include <display/core/MachineProfiles.h>
#include <display/core/ProfileImage.h>
#include <display/core/ProfileManager.h>
#include <display/models/profile.h>
#include <display/plugins/BLEScalePlugin.h>
#include <display/plugins/ShotHistoryPlugin.h>
#include <display/webassets/web_ui_manifest.h>
#include <esp32-hal-psram.h>
#include <esp_system.h>
#include <esp_timer.h>
#ifndef GAGGIMATE_SIM
#include <esp_app_format.h>
#endif
#include <esp_core_dump.h>
#include <esp_err.h>
#include <esp_heap_caps.h>
#include <esp_partition.h>
#include <mbedtls/platform.h>
#include <vector>
#include <version.h>

static WebUIPlugin *g_webUIPlugin = nullptr;
constexpr unsigned long LOCAL_OTA_CONFIRM_TIMEOUT_MS = 60000;

// Route mbedTLS allocations to PSRAM.
static void *mbedtlsPsramCalloc(size_t n, size_t size) { // NOSONAR
    void *p = heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (p == nullptr) {
        p = heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    }
    return p;
}
static void mbedtlsPsramFree(void *p) { heap_caps_free(p); } // NOSONAR

WebUIPlugin::WebUIPlugin() : server(80) { g_webUIPlugin = this; }

void WebUIPlugin::setup(Controller *_controller, PluginManager *_pluginManager) {
    // Redirect mbedTLS allocations to PSRAM before any TLS (OTA) handshake runs, so the
    // ~32 KB handshake buffers don't exhaust the scarce internal-DRAM pool. See mbedtlsPsramCalloc.
    (void)mbedtls_platform_set_calloc_free(mbedtlsPsramCalloc, mbedtlsPsramFree);
    this->controller = _controller;
    this->profileManager = _controller->getProfileManager();
    this->pluginManager = _pluginManager;
    this->ota = new GitHubOTA(
        BUILD_GIT_VERSION, controller->getSystemInfo().version,
        RELEASE_URL + (controller->getSettings().getOTAChannel() == "latest" ? "latest" : "tag/nightly"),
        [this](uint8_t phase) {
            pluginManager->trigger("ota:update:phase", "phase", phase);
            updateOTAProgress(phase, 0);
        },
        [this](uint8_t phase, int progress) {
            pluginManager->trigger("ota:update:progress", "progress", progress);
            updateOTAProgress(phase, progress);
        },
        OTA_DISPLAY_FIRMWARE, OTA_DISPLAY_FILESYSTEM, "board-firmware.bin");
    pluginManager->on("controller:wifi:connect", [this](Event const &event) {
        apMode = event.getInt("AP");
        start();
    });
    // Intentionally do NOT stop the server on a WiFi disconnect: the listen
    // socket survives a reconnect, and tearing it down only to rebind moments
    // later races AsyncTCP's async close (bind: -8) and churns sockets in the
    // recovery path. The server keeps listening; clients reconnect on their own.
    pluginManager->on("controller:wifi:disconnect", [this](Event const &) {
        wsHandler.cleanupClients(); // drop dead websocket clients; keep the listener up
    });
    pluginManager->on("controller:ready", [this](Event const &) {
        ota->setControllerVersion(controller->getSystemInfo().version);
        ota->init();
    });
    pluginManager->on("controller:bluetooth:connect", [this](Event const &) {
        ota->setControllerVersion(controller->getSystemInfo().version);
    });
    pluginManager->on("ota:local:confirm", [this](Event const &) { handleLocalOtaConfirm(); });
    pluginManager->on("ota:local:confirm:cancel", [this](Event const &) { handleLocalOtaConfirmCancel(); });
    wsHandler.setup(controller, pluginManager);
    wsHandler.onOtaSettings([this](JsonDocument &request) { handleOTASettings(request); });
    wsHandler.onOtaStart([this](JsonDocument &request) { handleOTAStart(request); });
    wsHandler.setUpdateAvailableProvider([this] { return ota->isUpdateAvailable() || ota->isUpdateAvailable(true); });

    setupServer();
}

void WebUIPlugin::loop() {
    if (localOtaEnablePending && localOtaEnablePendingAt != 0 &&
        millis() - localOtaEnablePendingAt > LOCAL_OTA_CONFIRM_TIMEOUT_MS) {
        pluginManager->trigger("ota:local:confirm:cancel");
    }
    if (pendingRestartAt != 0 && millis() >= pendingRestartAt) {
        pendingRestartAt = 0;
        ESP.restart();
        releaseLocalOtaReservation();
    }
    if (localControllerOtaPending) {
        localControllerOtaPending = false;
        updating = true;
        pluginManager->trigger("ota:update:start", "component", String("controller"));
        ota->flashLocalController(controller->getClientController()->getOtaSender());
        pluginManager->trigger("ota:update:end");
        updating = false;
        cleanupLocalOtaUpload(false);
    }
    if (updating) {
        // Pass which component is being flashed: a controller update streams the
        // firmware over the controller link (BLE wants low latency), a display update
        // is over Wi-Fi (wants BLE to stay out of the radio's way). "" = both.
        pluginManager->trigger("ota:update:start", "component", updateComponent);
        ota->update(updateComponent != "display", updateComponent != "controller",
                    controller->getClientController()->getOtaSender());
        pluginManager->trigger("ota:update:end");
        updating = false;
    }
    if (!serverRunning) {
        return;
    }
    const unsigned long now = millis();
    // Skip the (blocking, TLS) update check while a process is active: a brew/steam/grind
    // must not have the control loop stalled for the duration of the handshake, nor compete
    // with it for memory. isActive() is the reliable "a process is running" signal. Subtraction
    // (not now > last + interval) keeps the interval check millis()-rollover-safe.
    if (!controller->isActive() && (lastUpdateCheck == 0 || now - lastUpdateCheck > UPDATE_CHECK_INTERVAL)) {
        ota->checkForUpdates();
        pluginManager->trigger("ota:update:status", "value", ota->isUpdateAvailable() || ota->isUpdateAvailable(true));
        lastUpdateCheck = now;
        updateOTAStatus(ota->getCurrentVersion());
    }
    wsHandler.loop(now);
    if (now > lastDns + DNS_PERIOD && dnsServer != nullptr) {
        lastDns = now;
        dnsServer->processNextRequest();
    }
}

// Linear lookup over the embedded asset table (~60 entries) — a couple of
// strcmps per request, negligible next to the network round-trip.
static const WebAsset *findWebAsset(const String &path) {
    for (size_t i = 0; i < WEB_ASSETS_COUNT; i++) {
        if (path == WEB_ASSETS[i].path) {
            return &WEB_ASSETS[i];
        }
    }
    return nullptr;
}

void WebUIPlugin::serveWebAsset(AsyncWebServerRequest *request) {
    String path = request->url();
    if (path.isEmpty() || path == "/") {
        path = WEB_UI_INDEX_PATH;
    }

    const WebAsset *asset = findWebAsset(path);
    if (asset == nullptr && !path.startsWith("/assets/")) {
        // SPA client-side routes (e.g. /settings, /profiles) aren't real files —
        // fall back to index.html. A miss under /assets/ is a genuine 404, not a
        // route, so it is not rewritten.
        asset = findWebAsset(WEB_UI_INDEX_PATH);
    }
    if (asset == nullptr) {
        request->send(404, "text/plain", "Not found");
        return;
    }

    // Serve straight from the memory-mapped flash blob — no copy into RAM, no
    // filesystem read. AsyncProgmemResponse streams from the pointer in chunks.
    AsyncWebServerResponse *response =
        request->beginResponse(200, asset->contentType, gWebUiBlobStart + asset->offset, asset->length);
    if (asset->gzip) {
        response->addHeader("Content-Encoding", "gzip");
    }
    // Content-hashed build assets (/assets/<hash>.js) never change for a given URL — cache them forever. index.html and
    // other unhashed files must revalidate so a new build is picked up after an update. [GM-83]
    if (path.startsWith("/assets/")) {
        response->addHeader("Cache-Control", "public, max-age=31536000, immutable");
    } else {
        response->addHeader("Cache-Control", "no-cache");
    }
    request->send(response);
}

void WebUIPlugin::setupServer() {
    server.on("/connecttest.txt", [](AsyncWebServerRequest *request) {
        request->redirect("http://logout.net");
    }); // windows 11 captive portal workaround
    server.on("/wpad.dat", [](AsyncWebServerRequest *request) {
        request->send(404);
    }); // Honestly don't understand what this is but a 404 stops win 10 keep calling this repeatedly and panicking the esp32
        // :)
    server.on("/generate_204",
              [](AsyncWebServerRequest *request) { request->redirect(LOCAL_URL); }); // android captive portal redirect
    server.on("/redirect", [](AsyncWebServerRequest *request) { request->redirect(LOCAL_URL); });            // microsoft redirect
    server.on("/hotspot-detect.html", [](AsyncWebServerRequest *request) { request->redirect(LOCAL_URL); }); // apple call home
    server.on("/canonical.html",
              [](AsyncWebServerRequest *request) { request->redirect(LOCAL_URL); });       // firefox captive portal call home
    server.on("/success.txt", [](AsyncWebServerRequest *request) { request->send(200); }); // firefox captive portal call home
    server.on("/ncsi.txt", [](AsyncWebServerRequest *request) { request->redirect(LOCAL_URL); }); // windows call home
    server.on("/api/settings", [this](AsyncWebServerRequest *request) { handleSettings(request); });
    server.on("/api/status", [this](AsyncWebServerRequest *request) {
        AsyncResponseStream *response = request->beginResponseStream("application/json");
        JsonDocument doc(&psramAllocator);
        doc["mode"] = controller->getMode();
        doc["tt"] = controller->getTargetTemp();
        doc["ct"] = controller->getCurrentTemp();
        serializeJson(doc, *response);
        request->send(response);
    });
    server.on("/api/scales/list", [this](AsyncWebServerRequest *request) { handleBLEScaleList(request); });
    server.on("/api/scales/connect", [this](AsyncWebServerRequest *request) { handleBLEScaleConnect(request); });
    server.on("/api/scales/scan", [this](AsyncWebServerRequest *request) { handleBLEScaleScan(request); });
    server.on("/api/scales/info", [this](AsyncWebServerRequest *request) { handleBLEScaleInfo(request); });
    server.on("/api/scales/forget", [this](AsyncWebServerRequest *request) { handleBLEScaleForget(request); });
    FS *fs = &LittleFS;
    if (controller->isSDCard()) {
        fs = &SD_MMC;
    }
    machineProfiles = new MachineProfileStore(*fs);
    server.on("/api/machine-profiles", [this](AsyncWebServerRequest *request) { handleMachineProfiles(request); });
    server
        .on(AsyncURIMatcher::prefix("/api/history/"), HTTP_ANY,
            [](AsyncWebServerRequest *request) { request->send(503, "text/plain", "Update in progress"); })
        .setFilter([this](AsyncWebServerRequest *) { return controller->isUpdating(); });
    server.serveStatic("/api/history/", *fs, "/h/").setCacheControl("no-store");
    server.on("/api/history/index.bin", HTTP_GET, [this, fs](AsyncWebServerRequest *request) {
        // Serve the binary index file directly
        if (fs->exists("/h/index.bin")) {
            request->send(*fs, "/h/index.bin", "application/octet-stream");
        } else {
            request->send(404, "text/plain", "Index not found");
        }
    });
    server.on("/api/history/recent.bin", HTTP_GET, [this](AsyncWebServerRequest *request) {
        // The most recent non-deleted shots, newest first, as a regular shot
        // index (SIDX header + entries) — same binary format as index.bin,
        // just truncated, so clients reuse the index.bin parser.
        constexpr long MAX_RECENT_LIMIT = 50;
        long limit = 8;
        if (request->hasArg("limit")) {
            limit = constrain(request->arg("limit").toInt(), 1L, MAX_RECENT_LIMIT);
        }

        auto *entries = static_cast<ShotIndexEntry *>(ps_malloc(limit * sizeof(ShotIndexEntry)));
        if (entries == nullptr) {
            request->send(500, "text/plain", "Out of memory");
            return;
        }
        size_t count = ShotHistory.readRecentEntries(entries, limit);

        ShotIndexHeader header{};
        header.magic = SHOT_INDEX_MAGIC;
        header.version = SHOT_INDEX_VERSION;
        header.entrySize = SHOT_INDEX_ENTRY_SIZE;
        header.entryCount = count;
        header.nextId = 0; // meaningless for a partial view

        AsyncResponseStream *response = request->beginResponseStream("application/octet-stream");
        response->addHeader("Cache-Control", "no-store");
        response->write(reinterpret_cast<const uint8_t *>(&header), sizeof(header));
        response->write(reinterpret_cast<const uint8_t *>(entries), count * sizeof(ShotIndexEntry));
        free(entries);
        request->send(response);
    });
    server.on("/api/core-dump", HTTP_GET, [this](AsyncWebServerRequest *request) { handleCoreDumpDownload(request); });
    server.on(
        "/api/ota/upload", HTTP_POST, [this](AsyncWebServerRequest *request) { handleLocalOtaUpload(request); }, nullptr,
        [this](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
            handleLocalOtaUploadBody(request, data, len, index, total);
        });
    server.on(
        "/api/profiles/image", HTTP_ANY, [this](AsyncWebServerRequest *request) { handleProfileImage(request); }, nullptr,
        [this](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
            handleProfileImageBody(request, data, len, index, total);
        });
    // The web UI is embedded in firmware flash and served from the memory-mapped blob (see serveWebAsset). It is no
    // longer in LittleFS, so OTA never touches the partition holding profiles/shots. The catch-all onNotFound handles
    // every path not claimed by an explicit server.on()/api route above. [GM-106]
    server.onNotFound([this](AsyncWebServerRequest *request) { serveWebAsset(request); });
    wsHandler.attach(server);
}

void WebUIPlugin::start() {
    if (serverRunning) {
        // Already listening. The 0.0.0.0:80 listen socket survives a WiFi
        // reconnect, so re-running end()+begin() only races AsyncTCP's async
        // socket close and fails to rebind ("bind: -8, port in use"). A transient
        // STA reconnect needs nothing done here.
        return;
    }
    if (!pluginHooksRegistered) {
        // Fired here, not in setup(), so plugins set up after this one still get to register before the server listens
        Event serverEvent;
        serverEvent.id = "webui:server:register";
        serverEvent.setPointer("server", &server);
        pluginManager->trigger(serverEvent);
        Event wsEvent;
        wsEvent.id = "webui:ws:register";
        wsEvent.setPointer("ws", &wsHandler);
        pluginManager->trigger(wsEvent);
        pluginHooksRegistered = true;
    }
    server.begin();
    ESP_LOGI("WebUIPlugin", "Started webserver");
    if (apMode) {
        dnsServer = std::make_unique<DNSServer>();
        dnsServer->setTTL(3600);
        dnsServer->start(53, "*", WIFI_AP_IP);
        ESP_LOGI("WebUIPlugin", "Started catchall DNS for captive portal");
    }
    lastUpdateCheck = millis();
    serverRunning = true;
}

void WebUIPlugin::stop() {
    if (!serverRunning)
        return;
    wsHandler.closeAll();
    server.end();
    if (dnsServer != nullptr) {
        dnsServer->stop();
        dnsServer.reset();
    }
    serverRunning = false;
    ESP_LOGI("WebUIPlugin", "WebUIPlugin stopped (wifi disconnected)");
}

void WebUIPlugin::handleOTASettings(JsonDocument &request) {
    if (request["update"].as<bool>()) {
        if (!request["channel"].isNull()) {
            controller->getSettings().setOTAChannel(request["channel"].as<String>() == "latest" ? "latest" : "nightly");
            ota->setReleaseUrl(RELEASE_URL + (controller->getSettings().getOTAChannel() == "latest" ? "latest" : "tag/nightly"));
            lastUpdateCheck = 0;
        }
    }
    updateOTAStatus("Checking...");
}

void WebUIPlugin::handleOTAStart(JsonDocument &request) {
    if (updating || localControllerOtaPending || pendingRestartAt != 0 || controller->isLocalOtaReserved()) {
        ESP_LOGW("WebUIPlugin", "OTA start refused while local firmware upload/flash is pending");
        return;
    }
    updating = true;
    if (request["cp"].is<String>()) {
        updateComponent = request["cp"].as<String>();
    } else {
        updateComponent = "";
    }
}

// Booleans are only touched when present, so a partial POST keeps the rest (GM-214).
static void writeMachineHardware(JsonObject object, const gm::MachineHardwareSettings &value) {
    object["ntcBrewNominalResistance"] = value.ntc_brew_nominal_resistance;
    object["ntcBrewSeriesResistance"] = value.ntc_brew_series_resistance;
    object["ntcBrewSupplyVoltage"] = value.ntc_brew_supply_voltage;
    object["ntcBrewBeta"] = value.ntc_brew_beta;
    object["ntcSteamNominalResistance"] = value.ntc_steam_nominal_resistance;
    object["ntcSteamSeriesResistance"] = value.ntc_steam_series_resistance;
    object["ntcSteamSupplyVoltage"] = value.ntc_steam_supply_voltage;
    object["ntcSteamBeta"] = value.ntc_steam_beta;
    object["tankLevelEnabled"] = value.tank_level_enabled;
    object["steamLevelEnabled"] = value.steam_level_enabled;
    object["steamLevelDebounceChecks"] = value.steam_level_debounce_checks;
}

static bool parseBoolArg(const String &value) {
    return !(value.isEmpty() || value == "0" || value.equalsIgnoreCase("false") || value.equalsIgnoreCase("off"));
}

void WebUIPlugin::handleMachineProfiles(AsyncWebServerRequest *request) {
    if (controller->isUpdating()) {
        request->send(503, "application/json", "{\"error\":\"Update in progress\"}");
        return;
    }
    JsonDocument doc(&psramAllocator);
    String error;
    bool ok = false;
    int status = 400;
    if (request->method() == HTTP_GET) {
        if (request->hasArg("id")) {
            ok = loadBuiltinMachineProfile(request->arg("id"), doc) || machineProfiles->load(request->arg("id"), doc, error);
            status = 404;
        } else {
            ok = machineProfiles->list(doc.to<JsonArray>(), error);
            if (ok)
                addBuiltinMachineProfiles(doc.as<JsonArray>());
            status = 500;
        }
    } else if (request->method() == HTTP_POST && request->hasArg("profile")) {
        const String raw = request->arg("profile");
        if (raw.length() > 3500 || deserializeJson(doc, raw))
            error = "Invalid machine profile JSON";
        else
            ok = machineProfiles->save(doc.as<JsonVariantConst>(), error, request->arg("replace") == "1");
    } else if (request->method() == HTTP_DELETE && request->hasArg("id")) {
        JsonDocument active(&psramAllocator);
        const String selection = controller->getSettings().getMachineProfileSelection();
        if (selection.length() && deserializeJson(active, selection))
            error = "Could not verify active machine profile";
        else if (active["id"].as<String>() == request->arg("id"))
            error = "Cannot delete the active machine profile";
        else
            ok = machineProfiles->remove(request->arg("id"), error);
        doc["ok"] = ok;
    } else
        error = "Invalid machine profile request";
    if (!ok) {
        doc.clear();
        doc["error"] = error;
    }
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    response->setCode(ok ? 200 : status);
    response->addHeader("Cache-Control", "no-store");
    serializeJson(doc, *response);
    request->send(response);
}

void WebUIPlugin::handleSettings(AsyncWebServerRequest *request) {
    const uint32_t previousHardwareHash = machineHardwareHash(controller->getSettings().getMachineHardware());
    // Dual-boiler fields are only exposed when the POST validator will accept them back.
    const bool hardwareSupported =
        controller->getSystemInfo().capabilities.dualBoiler && !controller->getSystemInfo().protocolMismatch;
    if (request->method() == HTTP_POST) {
        if (request->hasArg("setupStep")) {
            const String step = request->arg("setupStep");
            if (step != "machine" && step != "tests" && step != "plugins" && step != "wifi" && step != "done" &&
                step != "custom:plugins" && step != "custom:wifi" && step != "custom:done") {
                request->send(400, "application/json", "{\"error\":\"Invalid setup step\"}");
                return;
            }
        }
#ifdef GAGGIMATE_HEADLESS
        if (request->hasArg("localOtaEnabled") && parseBoolArg(request->arg("localOtaEnabled"))) {
            request->send(403, "application/json",
                          "{\"error\":\"Local firmware upload requires on-device confirmation, unavailable on headless builds\"}");
            return;
        }
#endif
        String profileError;
        if (!validateMachineProfileRequest(request, controller->getSystemInfo(), hardwareSupported, profileError)) {
            JsonDocument failure;
            failure["error"] = profileError;
            String body;
            serializeJson(failure, body);
            request->send(400, "application/json", body);
            return;
        }
        bool hardwareRequest = false;
        JsonDocument currentHardware;
        writeMachineHardware(currentHardware.to<JsonObject>(), controller->getSettings().getMachineHardware());
        for (auto field : currentHardware.as<JsonObject>()) {
            if (!request->hasArg(field.key().c_str()))
                continue;
            const String raw = request->arg(field.key().c_str());
            hardwareRequest |= field.value().is<bool>() ? parseBoolArg(raw) != field.value().as<bool>()
                                                        : std::fabs(raw.toFloat() - field.value().as<float>()) > 0.000001f;
        }
        const auto &currentSettings = controller->getSettings();
        const bool refillRequest =
            (request->hasArg("steamRefillMode") &&
             request->arg("steamRefillMode").toInt() != currentSettings.getSteamRefillMode()) ||
            (request->hasArg("steamRefillPostClearSeconds") &&
             request->arg("steamRefillPostClearSeconds").toInt() != currentSettings.getSteamRefillPostClearSeconds());
        const bool profileChanged =
            request->hasArg("machineProfileSelection") &&
            request->arg("machineProfileSelection") != controller->getSettings().getMachineProfileSelection();
        if ((profileChanged || hardwareRequest || refillRequest) &&
            (controller->isActive() || controller->isUpdating() || controller->isAutotuning())) {
            request->send(409, "application/json",
                          "{\"error\":\"Stop the current process before applying a machine configuration\"}");
            return;
        }
        if (profileChanged || hardwareRequest || refillRequest)
            controller->activateStandby();
        bool saved = false;
        controller->getSettings().batchUpdate([this, request, &saved, &profileError](Settings *settings) {
            if (request->hasArg("machineProfileSelection") &&
                !settings->setMachineProfileSelection(request->arg("machineProfileSelection"))) {
                profileError = "Could not create machine profile reference; previous selection retained";
                return;
            }
            if (request->hasArg("ntcBrewNominalResistance"))
                settings->setNtcBrewNominalResistance(request->arg("ntcBrewNominalResistance").toFloat());
            if (request->hasArg("ntcBrewSeriesResistance"))
                settings->setNtcBrewSeriesResistance(request->arg("ntcBrewSeriesResistance").toFloat());
            if (request->hasArg("ntcBrewSupplyVoltage"))
                settings->setNtcBrewSupplyVoltage(request->arg("ntcBrewSupplyVoltage").toFloat());
            if (request->hasArg("ntcBrewBeta"))
                settings->setNtcBrewBeta(request->arg("ntcBrewBeta").toFloat());
            if (request->hasArg("ntcSteamNominalResistance"))
                settings->setNtcSteamNominalResistance(request->arg("ntcSteamNominalResistance").toFloat());
            if (request->hasArg("ntcSteamSeriesResistance"))
                settings->setNtcSteamSeriesResistance(request->arg("ntcSteamSeriesResistance").toFloat());
            if (request->hasArg("ntcSteamSupplyVoltage"))
                settings->setNtcSteamSupplyVoltage(request->arg("ntcSteamSupplyVoltage").toFloat());
            if (request->hasArg("ntcSteamBeta"))
                settings->setNtcSteamBeta(request->arg("ntcSteamBeta").toFloat());
            if (request->hasArg("tankLevelEnabled"))
                settings->setTankLevelEnabled(request->arg("tankLevelEnabled") == "1");
            if (request->hasArg("steamLevelEnabled"))
                settings->setSteamLevelEnabled(request->arg("steamLevelEnabled") == "1");
            if (request->hasArg("systemLedFunction"))
                settings->setSystemLedFunction(request->arg("systemLedFunction").toInt());
            if (request->hasArg("baristaLedFunction"))
                settings->setBaristaLedFunction(request->arg("baristaLedFunction").toInt());
            if (request->hasArg("systemLedBrightness"))
                settings->setSystemLedBrightness(request->arg("systemLedBrightness").toInt());
            if (request->hasArg("systemLedMinBrightness"))
                settings->setSystemLedMinBrightness(request->arg("systemLedMinBrightness").toInt());
            if (request->hasArg("systemLedCycleTimeMs"))
                settings->setSystemLedCycleTimeMs(request->arg("systemLedCycleTimeMs").toInt());
            if (request->hasArg("baristaLedBrightness"))
                settings->setBaristaLedBrightness(request->arg("baristaLedBrightness").toInt());
            if (request->hasArg("baristaLedMinBrightness"))
                settings->setBaristaLedMinBrightness(request->arg("baristaLedMinBrightness").toInt());
            if (request->hasArg("baristaLedCycleTimeMs"))
                settings->setBaristaLedCycleTimeMs(request->arg("baristaLedCycleTimeMs").toInt());
            if (request->hasArg("steamRefillMode"))
                settings->setSteamRefillMode(request->arg("steamRefillMode").toInt());
            if (request->hasArg("steamRefillPostClearSeconds"))
                settings->setSteamRefillPostClearSeconds(request->arg("steamRefillPostClearSeconds").toInt());
            if (request->hasArg("steamLevelDebounceChecks"))
                settings->setSteamLevelDebounceChecks(request->arg("steamLevelDebounceChecks").toInt());
            if (request->hasArg("defaultSteamMode"))
                settings->setDefaultSteamMode(request->arg("defaultSteamMode").toInt());
            if (request->hasArg("startupMode"))
                settings->setStartupMode(request->arg("startupMode") == "brew" ? MODE_BREW : MODE_STANDBY);
            if (request->hasArg("startupProfile"))
                settings->setStartupProfile(request->arg("startupProfile"));
            if (request->hasArg("targetSteamTemp"))
                settings->setTargetSteamTemp(request->arg("targetSteamTemp").toInt());
            if (request->hasArg("targetWaterTemp"))
                settings->setTargetWaterTemp(request->arg("targetWaterTemp").toInt());
            if (request->hasArg("temperatureOffset"))
                settings->setTemperatureOffset(request->arg("temperatureOffset").toInt());
            if (request->hasArg("pressureOffset"))
                settings->setPressureOffset(request->arg("pressureOffset").toFloat());
            if (request->hasArg("pressureScaling"))
                settings->setPressureScaling(request->arg("pressureScaling").toFloat());
            if (request->hasArg("scaleFactor1") || request->hasArg("scaleFactor2")) {
                float sf1 = settings->getScaleFactor1();
                float sf2 = settings->getScaleFactor2();
                if (request->hasArg("scaleFactor1")) {
                    sf1 = request->arg("scaleFactor1").toFloat();
                }
                if (request->hasArg("scaleFactor2")) {
                    sf2 = request->arg("scaleFactor2").toFloat();
                }
                settings->setScaleFactors(sf1, sf2);
            }
            if (request->hasArg("hardwareScaleSampleRateSps") || request->hasArg("hardwareScaleIdleAlpha") ||
                request->hasArg("hardwareScaleActiveAlpha")) {
                const uint16_t sampleRate = request->hasArg("hardwareScaleSampleRateSps")
                                                ? static_cast<uint16_t>(request->arg("hardwareScaleSampleRateSps").toInt())
                                                : settings->getHardwareScaleSampleRateSps();
                const float idleAlpha = request->hasArg("hardwareScaleIdleAlpha")
                                            ? request->arg("hardwareScaleIdleAlpha").toFloat()
                                            : settings->getHardwareScaleIdleAlpha();
                const float activeAlpha = request->hasArg("hardwareScaleActiveAlpha")
                                              ? request->arg("hardwareScaleActiveAlpha").toFloat()
                                              : settings->getHardwareScaleActiveAlpha();
                settings->setHardwareScaleConfiguration(sampleRate, idleAlpha, activeAlpha);
            }
            if (request->hasArg("preferredScaleSource"))
                settings->setPreferredScaleSource(request->arg("preferredScaleSource"));
            if (request->hasArg("heaterCoordinationEnabled"))
                settings->setHeaterCoordinationEnabled(parseBoolArg(request->arg("heaterCoordinationEnabled")));
            if (request->hasArg("heaterHandoverMs"))
                settings->setHeaterHandoverMs(request->arg("heaterHandoverMs").toInt());
            if (request->hasArg("steamPid"))
                settings->setSteamPid(request->arg("steamPid"));
            if (request->hasArg("pid"))
                settings->setPid(request->arg("pid"));
            if (request->hasArg("pumpModelCoeffs"))
                settings->setPumpModelCoeffs(request->arg("pumpModelCoeffs"));
            if (request->hasArg("pumpSlipCoeffs"))
                settings->setPumpSlipCoeffs(request->arg("pumpSlipCoeffs"));
            if (request->hasArg("wifiSsid"))
                settings->setWifiSsid(request->arg("wifiSsid"));
            if (request->hasArg("mdnsName"))
                settings->setMdnsName(request->arg("mdnsName"));
            if (request->hasArg("wifiPassword") && request->arg("wifiPassword") != "---unchanged---")
                settings->setWifiPassword(request->arg("wifiPassword"));
            if (request->hasArg("apPassword") && request->arg("apPassword").length() >= WIFI_AP_PASSWORD_MIN_LENGTH)
                settings->setWifiApPassword(request->arg("apPassword"));
            if (request->hasArg("setupStep"))
                settings->setSetupStep(request->arg("setupStep"));
            if (request->hasArg("setupDone"))
                settings->setSetupDone(parseBoolArg(request->arg("setupDone")));
            if (request->hasArg("homekit"))
                settings->setHomekit(parseBoolArg(request->arg("homekit")));
            if (request->hasArg("localOtaEnabled")) {
                const bool requested = parseBoolArg(request->arg("localOtaEnabled"));
                const bool current = settings->isLocalOtaEnabled();
                if (requested && !current) {
                    if (!localOtaEnablePending) {
                        localOtaEnablePending = true;
                        localOtaEnablePendingAt = millis();
                        pluginManager->trigger("ota:local:confirm:request", "message",
                                               "Enable local firmware uploads on this device?");
                    }
                } else if (!requested) {
                    if (localOtaEnablePending || localOtaUploadPendingConfirm) {
                        pluginManager->trigger("ota:local:confirm:cancel");
                    }
                    if (otaUploadRequest != nullptr) {
                        cleanupLocalOtaUpload(true);
                    }
                    localOtaEnablePending = false;
                    localOtaEnablePendingAt = 0;
                    settings->setLocalOtaEnabled(false);
                }
            }
            if (request->hasArg("boilerFillActive"))
                settings->setBoilerFillActive(parseBoolArg(request->arg("boilerFillActive")));
            if (request->hasArg("startupFillTime"))
                settings->setStartupFillTime(request->arg("startupFillTime").toInt() * 1000);
            if (request->hasArg("steamFillTime"))
                settings->setSteamFillTime(request->arg("steamFillTime").toInt() * 1000);
            if (request->hasArg("smartDoseActive"))
                settings->setSmartDoseActive(parseBoolArg(request->arg("smartDoseActive")));
            if (request->hasArg("smartDoseAutomagic"))
                settings->setSmartDoseAutomagic(parseBoolArg(request->arg("smartDoseAutomagic")));
            if (request->hasArg("dosingCupEnabled"))
                settings->setDosingCupEnabled(parseBoolArg(request->arg("dosingCupEnabled")));
            if (request->hasArg("portafilterEnabled"))
                settings->setPortafilterEnabled(parseBoolArg(request->arg("portafilterEnabled")));
            if (request->hasArg("portafilterScale"))
                settings->setPortafilterScale(request->arg("portafilterScale"));
            if (request->hasArg("smartDoseMode"))
                settings->setSmartDoseMode(request->arg("smartDoseMode"));
            if (request->hasArg("manualDoseScale"))
                settings->setManualDoseScale(request->arg("manualDoseScale"));
            if (request->hasArg("smartDoseScale"))
                settings->setSmartDoseScale(request->arg("smartDoseScale"));
            if (request->hasArg("smartGrindActive"))
                settings->setSmartGrindActive(parseBoolArg(request->arg("smartGrindActive")));
            if (request->hasArg("smartGrindIp"))
                settings->setSmartGrindIp(request->arg("smartGrindIp"));
            if (request->hasArg("smartGrindMode"))
                settings->setSmartGrindMode(request->arg("smartGrindMode").toInt());
            if (request->hasArg("mahlkonigActive"))
                settings->setMahlkonigActive(parseBoolArg(request->arg("mahlkonigActive")));
            if (request->hasArg("mahlkonigRecipeProfiles"))
                settings->setMahlkonigRecipeProfiles(request->arg("mahlkonigRecipeProfiles"));
            if (request->hasArg("homeAssistant"))
                settings->setHomeAssistant(parseBoolArg(request->arg("homeAssistant")));
            if (request->hasArg("haUser"))
                settings->setHomeAssistantUser(request->arg("haUser"));
            if (request->hasArg("haPassword"))
                settings->setHomeAssistantPassword(request->arg("haPassword"));
            if (request->hasArg("haIP"))
                settings->setHomeAssistantIP(request->arg("haIP"));
            if (request->hasArg("haPort"))
                settings->setHomeAssistantPort(request->arg("haPort").toInt());
            if (request->hasArg("haTopic"))
                settings->setHomeAssistantTopic(request->arg("haTopic"));
            if (request->hasArg("momentaryButtons"))
                settings->setMomentaryButtons(parseBoolArg(request->arg("momentaryButtons")));
            if (request->hasArg("flushDuration"))
                settings->setFlushDuration(request->arg("flushDuration").toInt());
            if (request->hasArg("warnWaterLevel"))
                settings->setWarnWaterLevel(request->arg("warnWaterLevel").toInt());
            if (request->hasArg("warnFlush"))
                settings->setWarnFlush(request->arg("warnFlush").toInt());
            if (request->hasArg("warnSteamSwitch"))
                settings->setWarnSteamSwitch(request->arg("warnSteamSwitch").toInt());
            if (request->hasArg("warnScaleConnected"))
                settings->setWarnScaleConnected(request->arg("warnScaleConnected").toInt());
            if (request->hasArg("warnScaleBattery"))
                settings->setWarnScaleBattery(request->arg("warnScaleBattery").toInt());
            if (request->hasArg("warnTemperature"))
                settings->setWarnTemperature(request->arg("warnTemperature").toInt());
            if (request->hasArg("warnBackflush"))
                settings->setWarnBackflush(request->arg("warnBackflush").toInt());
            if (request->hasArg("warnDescaling"))
                settings->setWarnDescaling(request->arg("warnDescaling").toInt());
            if (request->hasArg("backflushIntervalDays"))
                settings->setBackflushIntervalDays(request->arg("backflushIntervalDays").toInt());
            if (request->hasArg("backflushIntervalShots"))
                settings->setBackflushIntervalShots(request->arg("backflushIntervalShots").toInt());
            if (request->hasArg("descalingIntervalWeeks"))
                settings->setDescalingIntervalWeeks(request->arg("descalingIntervalWeeks").toInt());
            if (request->hasArg("descalingIntervalShots"))
                settings->setDescalingIntervalShots(request->arg("descalingIntervalShots").toInt());
            if (request->hasArg("delayAdjust"))
                settings->setDelayAdjust(parseBoolArg(request->arg("delayAdjust")));
            if (request->hasArg("brewDelay"))
                settings->setBrewDelay(request->arg("brewDelay").toDouble());
            if (request->hasArg("grindDelay"))
                settings->setGrindDelay(request->arg("grindDelay").toDouble());
            if (request->hasArg("timezone"))
                settings->setTimezone(request->arg("timezone"));
            if (request->hasArg("clock24hFormat"))
                settings->setClockFormat(parseBoolArg(request->arg("clock24hFormat")));
            if (request->hasArg("standbyTimeout"))
                settings->setStandbyTimeout(request->arg("standbyTimeout").toInt() * 1000);
            if (request->hasArg("mainBrightness"))
                settings->setMainBrightness(request->arg("mainBrightness").toInt());
            if (request->hasArg("standbyBrightness"))
                settings->setStandbyBrightness(request->arg("standbyBrightness").toInt());
            if (request->hasArg("standbyBrightnessTimeout"))
                settings->setStandbyBrightnessTimeout(request->arg("standbyBrightnessTimeout").toInt() * 1000);
            if (request->hasArg("steamPumpPercentage"))
                settings->setSteamPumpPercentage(request->arg("steamPumpPercentage").toFloat());
            if (request->hasArg("steamPumpCutoff"))
                settings->setSteamPumpCutoff(request->arg("steamPumpCutoff").toFloat());
            if (request->hasArg("themeMode"))
                settings->setThemeMode(request->arg("themeMode").toInt());
            if (request->hasArg("statusDisplayMode"))
                settings->setStatusDisplayMode(request->arg("statusDisplayMode").toInt());
            if (request->hasArg("albaRefillInterlock"))
                settings->setAlbaRefillInterlock(request->arg("albaRefillInterlock") == "1");
            if (request->hasArg("sunriseIdle"))
                settings->setSunriseIdle(request->arg("sunriseIdle"));
            if (request->hasArg("sunriseActive"))
                settings->setSunriseActive(request->arg("sunriseActive"));
            if (request->hasArg("sunriseFinished"))
                settings->setSunriseFinished(request->arg("sunriseFinished"));
            if (request->hasArg("sunriseError"))
                settings->setSunriseError(request->arg("sunriseError"));
            if (request->hasArg("sunriseExtBrightness"))
                settings->setSunriseExtBrightness(request->arg("sunriseExtBrightness").toInt());
            if (request->hasArg("emptyTankDistance"))
                settings->setEmptyTankDistance(request->arg("emptyTankDistance").toInt());
            if (request->hasArg("fullTankDistance"))
                settings->setFullTankDistance(request->arg("fullTankDistance").toInt());
            if (request->hasArg("altRelayFunction"))
                settings->setAltRelayFunction(request->arg("altRelayFunction").toInt());
            if (request->hasArg("buttonBehavior"))
                settings->setButtonBehaviorList(explode(request->arg("buttonBehavior"), ','));
            if (request->hasArg("commutationGain"))
                settings->setCommutationGain(request->arg("commutationGain").toFloat());
            if (request->hasArg("convergenceGain"))
                settings->setConvergenceGain(request->arg("convergenceGain").toFloat());
            if (request->hasArg("integralGain"))
                settings->setIntegralGain(request->arg("integralGain").toFloat());
            if (request->hasArg("maxPumpPower"))
                settings->setMaxPumpPower(request->arg("maxPumpPower").toFloat());
            if (request->hasArg("minPumpPower"))
                settings->setMinPumpPower(request->arg("minPumpPower").toFloat());
            if (request->hasArg("savedScale"))
                settings->setSavedScale(request->arg("savedScale"));
            if (request->hasArg("savedScaleName"))
                settings->setSavedScaleName(request->arg("savedScaleName"));
            if (request->hasArg("autowakeupEnabled"))
                settings->setAutoWakeupEnabled(parseBoolArg(request->arg("autowakeupEnabled")));
            if (request->hasArg("autowakeupSchedules")) {
                std::vector<AutoWakeupSchedule> schedules = parseAutoWakeupSchedules(request->arg("autowakeupSchedules"));
                if (schedules.empty()) {
                    schedules.push_back(AutoWakeupSchedule("07:00")); // Default fallback
                }
                settings->setAutoWakeupSchedules(schedules);
            }
            saved = settings->save(true);
        });
        if (!saved) {
            JsonDocument failure;
            failure["error"] = (profileError.isEmpty() ? controller->getSettings().getSaveError() : profileError) +
                               ". Restart cancelled; retry saving.";
            String body;
            serializeJson(failure, body);
            request->send(500, "application/json", body);
            return;
        }
        pluginManager->trigger("settings:changed");
        controller->setTargetTemp(controller->getTargetTemp());
        controller->setPressureScale();
        controller->setMachineHardware();
        controller->setScaleFactors();
        controller->setHeaterSettings();
        controller->setPumpModelCoeffs();
    }

    JsonDocument doc(&psramAllocator);
    Settings const &settings = controller->getSettings();
    doc["controllerError"] = controller->getError();
    doc["machineHardwareConfiguration"] = hardwareSupported;
    doc["machineHardwareReady"] = controller->isMachineHardwareReady();
    if (request->method() == HTTP_POST)
        doc["machineHardwareApplyPending"] =
            previousHardwareHash != machineHardwareHash(settings.getMachineHardware()) && !controller->isMachineHardwareReady();
    doc["machineHardwareError"] = controller->isMachineHardwareError();
    doc["steamControlsAvailable"] = controller->isSteamControlsAvailable();
    if (hardwareSupported) {
        doc["defaultSteamMode"] = settings.getDefaultSteamMode();
        doc["systemLedFunction"] = settings.getSystemLedFunction();
        doc["baristaLedFunction"] = settings.getBaristaLedFunction();
        doc["systemLedBrightness"] = settings.getSystemLedBrightness();
        doc["systemLedMinBrightness"] = settings.getSystemLedMinBrightness();
        doc["systemLedCycleTimeMs"] = settings.getSystemLedCycleTimeMs();
        doc["baristaLedBrightness"] = settings.getBaristaLedBrightness();
        doc["baristaLedMinBrightness"] = settings.getBaristaLedMinBrightness();
        doc["baristaLedCycleTimeMs"] = settings.getBaristaLedCycleTimeMs();
        doc["steamRefillMode"] = settings.getSteamRefillMode();
        doc["steamRefillPostClearSeconds"] = settings.getSteamRefillPostClearSeconds();
        writeMachineHardware(doc.as<JsonObject>(), settings.getMachineHardware());
    }
    doc["startupMode"] = settings.getStartupMode() == MODE_BREW ? "brew" : "standby";
    doc["startupProfile"] = settings.getStartupProfile();
    doc["targetSteamTemp"] = settings.getTargetSteamTemp();
    doc["targetWaterTemp"] = settings.getTargetWaterTemp();
    if (!addMachineProfileSettings(doc, settings, controller->getSystemInfo(), hardwareSupported)) {
        request->send(500, "application/json", "{\"error\":\"Could not read machine profile settings\"}");
        return;
    }
    doc["setupDone"] = settings.isSetupDone();
    doc["setupStep"] = settings.getSetupStep();
    doc["homekit"] = settings.isHomekit();
    doc["homeAssistant"] = settings.isHomeAssistant();
    doc["haUser"] = settings.getHomeAssistantUser();
    doc["haPassword"] = settings.getHomeAssistantPassword();
    doc["haIP"] = settings.getHomeAssistantIP();
    doc["haPort"] = settings.getHomeAssistantPort();
    doc["haTopic"] = settings.getHomeAssistantTopic();
    doc["heaterCoordinationEnabled"] = settings.isHeaterCoordinationEnabled();
    doc["heaterHandoverMs"] = settings.getHeaterHandoverMs();
    doc["pid"] = settings.getPid();
    doc["steamPid"] = settings.getSteamPid();
    doc["pumpModelCoeffs"] = settings.getPumpModelCoeffs();
    doc["pumpSlipCoeffs"] = settings.getPumpSlipCoeffs();
    doc["wifiSsid"] = settings.getWifiSsid();
    doc["wifiPassword"] = apMode ? "---unchanged---" : settings.getWifiPassword();
    doc["apPassword"] = settings.getWifiApPassword();
    doc["mdnsName"] = settings.getMdnsName();
    doc["temperatureOffset"] = String(settings.getTemperatureOffset());
    doc["pressureOffset"] = String(settings.getPressureOffset());
    doc["pressureScaling"] = String(settings.getPressureScaling());
    doc["scaleFactor1"] = settings.getScaleFactor1();
    doc["scaleFactor2"] = settings.getScaleFactor2();
    doc["hardwareScaleSampleRateSps"] = settings.getHardwareScaleSampleRateSps();
    doc["hardwareScaleIdleAlpha"] = settings.getHardwareScaleIdleAlpha();
    doc["hardwareScaleActiveAlpha"] = settings.getHardwareScaleActiveAlpha();
    doc["preferredScaleSource"] = settings.getPreferredScaleSource();
    doc["boilerFillActive"] = settings.isBoilerFillActive();
    doc["localOtaEnabled"] = settings.isLocalOtaEnabled();
    doc["localOtaPendingConfirmation"] = localOtaEnablePending || localOtaUploadPendingConfirm;
    doc["startupFillTime"] = settings.getStartupFillTime() / 1000;
    doc["steamFillTime"] = settings.getSteamFillTime() / 1000;
    doc["smartDoseActive"] = settings.isSmartDoseActive();
    doc["smartDoseAutomagic"] = settings.isSmartDoseAutomagic();
    doc["dosingCupEnabled"] = settings.isDosingCupEnabled();
    doc["portafilterEnabled"] = settings.isPortafilterEnabled();
    doc["portafilterScale"] = settings.getPortafilterScale();
    doc["portafilterWeight"] = settings.getPortafilterWeight();
    doc["smartDoseMode"] = settings.getSmartDoseMode();
    doc["smartDoseScale"] = settings.getSmartDoseScale();
    doc["manualDoseScale"] = settings.getManualDoseScale();
    doc["dosingCupWeight"] = settings.getDosingCupWeight();
    doc["smartGrindActive"] = settings.isSmartGrindActive();
    doc["smartGrindIp"] = settings.getSmartGrindIp();
    doc["smartGrindMode"] = settings.getSmartGrindMode();
    doc["mahlkonigActive"] = settings.isMahlkonigActive();
    doc["mahlkonigRecipeProfiles"] = settings.getMahlkonigRecipeProfiles();
    doc["apMode"] = apMode; // read-only, the setup wizard offers Wi-Fi setup in AP mode
    doc["deviceIp"] = apMode ? WIFI_AP_IP.toString() : WiFi.localIP().toString(); // read-only, for plugin setup hints
    doc["momentaryButtons"] = settings.isMomentaryButtons();
    doc["flushDuration"] = settings.getFlushDuration();
    doc["warnWaterLevel"] = settings.getWarnWaterLevel();
    doc["warnFlush"] = settings.getWarnFlush();
    doc["warnSteamSwitch"] = settings.getWarnSteamSwitch();
    doc["warnScaleConnected"] = settings.getWarnScaleConnected();
    doc["warnScaleBattery"] = settings.getWarnScaleBattery();
    doc["warnTemperature"] = settings.getWarnTemperature();
    doc["warnBackflush"] = settings.getWarnBackflush();
    doc["warnDescaling"] = settings.getWarnDescaling();
    doc["backflushIntervalDays"] = settings.getBackflushIntervalDays();
    doc["backflushIntervalShots"] = settings.getBackflushIntervalShots();
    doc["descalingIntervalWeeks"] = settings.getDescalingIntervalWeeks();
    doc["descalingIntervalShots"] = settings.getDescalingIntervalShots();
    doc["lastBackflushTime"] = settings.getLastBackflushTime();
    doc["lastDescalingTime"] = settings.getLastDescalingTime();
    doc["shotsSinceBackflush"] = settings.getShotsSinceBackflush();
    doc["shotsSinceDescaling"] = settings.getShotsSinceDescaling();
    doc["brewDelay"] = settings.getBrewDelay();
    doc["grindDelay"] = settings.getGrindDelay();
    doc["delayAdjust"] = settings.isDelayAdjust();
    doc["timezone"] = settings.getTimezone();
    doc["clock24hFormat"] = settings.isClock24hFormat();
    doc["standbyTimeout"] = settings.getStandbyTimeout() / 1000;
    doc["mainBrightness"] = settings.getMainBrightness();
    doc["standbyBrightness"] = settings.getStandbyBrightness();
    doc["standbyBrightnessTimeout"] = settings.getStandbyBrightnessTimeout() / 1000;
    doc["steamPumpPercentage"] = settings.getSteamPumpPercentage();
    doc["steamPumpCutoff"] = settings.getSteamPumpCutoff();
    doc["themeMode"] = settings.getThemeMode();
    doc["statusDisplayMode"] = settings.getStatusDisplayMode();
    doc["albaRefillInterlock"] = settings.getAlbaRefillInterlock();
    doc["sunriseIdle"] = settings.getSunriseIdle();
    doc["sunriseActive"] = settings.getSunriseActive();
    doc["sunriseFinished"] = settings.getSunriseFinished();
    doc["sunriseError"] = settings.getSunriseError();
    doc["sunriseExtBrightness"] = settings.getSunriseExtBrightness();
    doc["emptyTankDistance"] = settings.getEmptyTankDistance();
    doc["fullTankDistance"] = settings.getFullTankDistance();
    doc["altRelayFunction"] = settings.getAltRelayFunction();
    // Add auto-wakeup settings to response
    doc["autowakeupEnabled"] = settings.isAutoWakeupEnabled();
    doc["buttonBehavior"] = implode(settings.getButtonBehaviorList(), ",");
    doc["commutationGain"] = settings.getCommutationGain();
    doc["convergenceGain"] = settings.getConvergenceGain();
    doc["integralGain"] = settings.getIntegralGain();
    doc["maxPumpPower"] = settings.getMaxPumpPower();
    doc["minPumpPower"] = settings.getMinPumpPower();
    doc["savedScale"] = settings.getSavedScale();
    doc["savedScaleName"] = settings.getSavedScaleName();

    // Add schedule format with days
    doc["autowakeupSchedules"] = serializeAutoWakeupSchedules(settings.getAutoWakeupSchedules());
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    serializeJson(doc, *response);
    request->send(response);

    if (request->method() == HTTP_POST && request->hasArg("restart"))
        ESP.restart();
}

void WebUIPlugin::handleBLEScaleList(AsyncWebServerRequest *request) {
    JsonDocument doc(&psramAllocator);
    JsonArray scalesArray = doc.to<JsonArray>();
    std::vector<DiscoveredDevice> devices = BLEScales.getDiscoveredScales();
    for (const DiscoveredDevice &device : BLEScales.getDiscoveredScales()) {
        JsonDocument scale(&psramAllocator);
        scale["uuid"] = device.getAddress().toString();
        scale["name"] = device.getName();
        scale["rssi"] = device.getRSSI();
        scalesArray.add(scale);
    }
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    serializeJson(doc, *response);
    request->send(response);
}

void WebUIPlugin::handleBLEScaleScan(AsyncWebServerRequest *request) {
    if (request->method() != HTTP_POST) {
        request->send(404);
        return;
    }
    BLEScales.scan();
    JsonDocument doc(&psramAllocator);
    doc["success"] = true;
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    serializeJson(doc, *response);
    request->send(response);
}

void WebUIPlugin::handleBLEScaleConnect(AsyncWebServerRequest *request) {
    if (request->method() != HTTP_POST) {
        request->send(404);
        return;
    }
    BLEScales.connect(request->arg("uuid").c_str());
    JsonDocument doc(&psramAllocator);
    doc["success"] = true;
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    serializeJson(doc, *response);
    request->send(response);
}

void WebUIPlugin::handleBLEScaleForget(AsyncWebServerRequest *request) {
    if (request->method() != HTTP_POST) {
        request->send(404);
        return;
    }
    BLEScales.forget();
    JsonDocument doc(&psramAllocator);
    doc["success"] = true;
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    serializeJson(doc, *response);
    request->send(response);
}

void WebUIPlugin::handleBLEScaleInfo(AsyncWebServerRequest *request) {
    JsonDocument doc(&psramAllocator);
    doc["connected"] = BLEScales.isConnected();
    doc["name"] = BLEScales.getName();
    doc["uuid"] = BLEScales.getUUID();
    doc["rssi"] = BLEScales.getRSSI();
    doc["saved"] = controller->getSettings().getSavedScale();
    doc["savedName"] = controller->getSettings().getSavedScaleName();
    doc["hasBattery"] = BLEScales.hasBatteryLevel();
    // Only surface the numeric when the scale reports one — a 255 sentinel
    // (REMOTE_SCALES_BATTERY_UNKNOWN) would otherwise render as a fake "255%".
    if (BLEScales.hasBatteryLevel()) {
        const uint8_t pct = BLEScales.getBatteryLevel();
        if (pct != REMOTE_SCALES_BATTERY_UNKNOWN) {
            doc["battery"] = pct;
        }
    }
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    serializeJson(doc, *response);
    request->send(response);
}

void WebUIPlugin::updateOTAStatus(const String &version) {
    if (!wsHandler.hasClients())
        return;
    Settings const &settings = controller->getSettings();
    JsonDocument doc(&psramAllocator);
    doc["latestVersion"] = ota->getCurrentVersion();
    doc["tp"] = "res:ota-settings";
    doc["displayUpdateAvailable"] = ota->isUpdateAvailable(false);
    doc["controllerUpdateAvailable"] = ota->isUpdateAvailable(true);
    doc["displayVersion"] = BUILD_GIT_VERSION;
    doc["controllerVersion"] = controller->getSystemInfo().version;
    doc["hardware"] = controller->getSystemInfo().hardware;
    doc["displayUptime"] = static_cast<uint32_t>(esp_timer_get_time() / 1000000LL);
    doc["displayResetReason"] = static_cast<int>(esp_reset_reason());
    doc["displayIPAddress"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "";
    doc["displayAPAddress"] = apMode ? WiFi.softAPIP().toString() : "";
    doc["latestVersion"] = ota->getCurrentVersion();
    doc["channel"] = settings.getOTAChannel();
    doc["updating"] = updating;
    // LittleFS usage metrics
    {
        size_t total = LittleFS.totalBytes();
        size_t used = LittleFS.usedBytes();
        size_t freeBytes = total > used ? (total - used) : 0;
        doc["spiffsTotal"] = static_cast<uint32_t>(total);
        doc["spiffsUsed"] = static_cast<uint32_t>(used);
        doc["spiffsFree"] = static_cast<uint32_t>(freeBytes);
        if (total > 0) {
            doc["spiffsUsedPct"] = static_cast<uint8_t>((used * 100) / total);
        }
    }
    // Memory usage metrics
    {
        size_t free = heap_caps_get_free_size(MALLOC_CAP_DEFAULT | MALLOC_CAP_INTERNAL);
        size_t largest = heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT | MALLOC_CAP_INTERNAL);
        size_t total = heap_caps_get_total_size(MALLOC_CAP_DEFAULT | MALLOC_CAP_INTERNAL);
        doc["heapFree"] = static_cast<uint32_t>(free);
        doc["heapLargest"] = static_cast<uint32_t>(largest);
        doc["heapTotal"] = static_cast<uint32_t>(total);
    }
    doc["controllerTaskHealth"] = controller->isTaskHealthy();
#ifndef GAGGIMATE_HEADLESS
    doc["uiTaskHealth"] = controller->getUI()->isTaskHealthy();
#endif
    if (controller->isSDCard()) {
        const uint64_t total = SD_MMC.cardSize();
        const uint64_t used = SD_MMC.usedBytes();
        const uint64_t freeBytes = total > used ? (total - used) : 0;
        doc["sdTotal"] = total;
        doc["sdUsed"] = used;
        doc["sdFree"] = freeBytes;
        if (total > 0) {
            // Provide integer percentage to avoid float JSON
            doc["sdUsedPct"] = static_cast<uint8_t>((used * 100) / total);
        }
    }
    wsHandler.broadcastJson(doc);
}

void WebUIPlugin::updateOTAProgress(uint8_t phase, int progress) {
    if (!wsHandler.hasClients())
        return;
    JsonDocument doc(&psramAllocator);
    doc["tp"] = "evt:ota-progress";
    doc["phase"] = phase;
    doc["progress"] = progress;
    wsHandler.broadcastJson(doc);
}

static String profileImageTempPath(const String &id) { return String(profile_image::DIR) + "/" + id + ".tmp"; }

void WebUIPlugin::handleProfileImageBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    if (request->method() != HTTP_POST)
        return;
    const String id = request->arg("id");
    if (index == 0) {
        if (imageUploadFile)
            imageUploadFile.close();
        imageUploadRequest = request;
        imageUploadError = "";
        if (!controller->isSDCard())
            imageUploadError = "No SD card";
        else if (controller->isUpdating())
            imageUploadError = "Update in progress";
        else if (!profile_image::isValidId(id) || !profileManager->profileExists(id))
            imageUploadError = "Unknown profile";
        else if (total != profile_image::FILE_BYTES || len < profile_image::HEADER_BYTES)
            imageUploadError = "Image must be 300x300";
        else {
            uint32_t header = 0;
            memcpy(&header, data, sizeof(header));
            if (header != profile_image::HEADER)
                imageUploadError = "Invalid image header";
        }
        if (imageUploadError.isEmpty()) {
            SD_MMC.mkdir(profile_image::DIR);
            imageUploadFile = SD_MMC.open(profileImageTempPath(id), FILE_WRITE);
            if (!imageUploadFile)
                imageUploadError = "Could not write to SD card";
        }
    }
    if (request != imageUploadRequest || !imageUploadError.isEmpty() || !imageUploadFile)
        return;
    if (imageUploadFile.write(data, len) != len) {
        imageUploadError = "Could not write to SD card";
        imageUploadFile.close();
        SD_MMC.remove(profileImageTempPath(id));
        return;
    }
    if (index + len == total) {
        imageUploadFile.close();
        SD_MMC.remove(profile_image::path(id));
        if (!SD_MMC.rename(profileImageTempPath(id).c_str(), profile_image::path(id).c_str()))
            imageUploadError = "Could not write to SD card";
    }
}

void WebUIPlugin::handleProfileImage(AsyncWebServerRequest *request) {
    const String id = request->arg("id");
    if (!controller->isSDCard()) {
        request->send(404, "text/plain", "No SD card");
        return;
    }
    if (controller->isUpdating()) {
        request->send(503, "text/plain", "Update in progress");
        return;
    }
    if (!profile_image::isValidId(id)) {
        request->send(400, "text/plain", "Invalid profile id");
        return;
    }
    switch (request->method()) {
    case HTTP_GET:
        if (SD_MMC.exists(profile_image::path(id)))
            request->send(SD_MMC, profile_image::path(id), "application/octet-stream");
        else
            request->send(404, "text/plain", "No image");
        return;
    case HTTP_DELETE:
        SD_MMC.remove(profile_image::path(id));
        pluginManager->trigger("profiles:image:change", "id", id);
        request->send(200, "application/json", "{}");
        return;
    case HTTP_POST: {
        if (request != imageUploadRequest) {
            request->send(400, "text/plain", "Image must be 300x300");
            return;
        }
        imageUploadRequest = nullptr;
        if (imageUploadFile) {
            imageUploadFile.close(); // body ended short of Content-Length
            imageUploadError = "Incomplete upload";
        }
        if (!imageUploadError.isEmpty()) {
            request->send(400, "text/plain", imageUploadError);
            return;
        }
        pluginManager->trigger("profiles:image:change", "id", id);
        request->send(200, "application/json", "{}");
        return;
    }
    default:
        request->send(405);
    }
}

void WebUIPlugin::handleCoreDumpDownload(AsyncWebServerRequest *request) {
    // Check if core dump is available
    size_t coreAddr, coreSize;
    if (esp_core_dump_image_get(&coreAddr, &coreSize) != ESP_OK || coreSize == 0) {
        request->send(404, "text/plain", "No core dump available");
        return;
    }

    // Find the coredump partition
    const esp_partition_t *coredump_partition =
        esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_COREDUMP, nullptr);
    if (coredump_partition == nullptr) {
        request->send(500, "text/plain", "Core dump partition not found");
        return;
    }

    ESP_LOGI("WebUIPlugin", "Streaming core dump: %d bytes from 0x%x", coreSize, coreAddr);

    // Create a streaming response
    AsyncWebServerResponse *response =
        request->beginResponse("application/octet-stream", coreSize,
                               [coredump_partition, coreSize](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
                                   // Calculate how much to read
                                   size_t remaining = coreSize - index;
                                   size_t toRead = (remaining < maxLen) ? remaining : maxLen;

                                   if (toRead == 0)
                                       return 0;

                                   // Read from partition
                                   esp_err_t err = esp_partition_read(coredump_partition, index, buffer, toRead);
                                   if (err != ESP_OK) {
                                       ESP_LOGE("WebUIPlugin", "Failed to read core dump: %s", esp_err_to_name(err));
                                       return 0;
                                   }

                                   return toRead;
                               });

    // Set appropriate headers
    response->addHeader("Content-Disposition", "attachment; filename=\"coredump.bin\"");
    response->addHeader("Cache-Control", "no-cache");

    request->send(response);
}

void WebUIPlugin::handleLocalOtaUploadBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index,
                                           size_t total) {
    if (request->method() != HTTP_POST || !controller->getSettings().isLocalOtaEnabled())
        return;
#ifdef GAGGIMATE_SIM
    (void)data;
    (void)len;
    (void)index;
    (void)total;
    return;
#else
    const String cp = request->arg("cp");
    if (index == 0) {
#ifdef GAGGIMATE_HEADLESS
        return;
#endif
        if (otaUploadRequest != nullptr && request != otaUploadRequest) {
            otaUploadRejectedRequests.push_back(request);
            request->onDisconnect([this, request]() {
                auto it = std::find(otaUploadRejectedRequests.begin(), otaUploadRejectedRequests.end(), request);
                if (it != otaUploadRejectedRequests.end()) {
                    otaUploadRejectedRequests.erase(it);
                }
            });
            return;
        }
        if (localOtaUploadPendingConfirm || pendingRestartAt != 0 || localControllerOtaPending || updating ||
            controller->isLocalOtaReserved()) {
            otaUploadRejectedRequests.push_back(request);
            request->onDisconnect([this, request]() {
                auto it = std::find(otaUploadRejectedRequests.begin(), otaUploadRejectedRequests.end(), request);
                if (it != otaUploadRejectedRequests.end()) {
                    otaUploadRejectedRequests.erase(it);
                }
            });
            return;
        }
        if (otaUploadHandle != 0) {
            esp_ota_abort(otaUploadHandle);
            otaUploadHandle = 0;
        }
        otaUploadPartition = nullptr;
        if (otaUploadFile) {
            otaUploadFile.close();
        }
        otaUploadRequest = request;
        request->onDisconnect([this, request]() {
            if (otaUploadRequest == request) {
                cleanupLocalOtaUpload(true);
            }
        });
        otaUploadError = "";
        otaUploadStatus = 400;
        otaUploadComponent = cp;

        if (controller->isActive()) {
            otaUploadError = "Stop active process before flashing";
            otaUploadStatus = 409;
        } else if (updating || localControllerOtaPending || pendingRestartAt != 0 || controller->isLocalOtaReserved() ||
                   localOtaUploadPendingConfirm) {
            otaUploadError = "Update already in progress";
            otaUploadStatus = 409;
        } else if (controller->isAutotuning()) {
            otaUploadError = "Stop autotune before flashing";
            otaUploadStatus = 409;
        } else if (cp != "display" && cp != "controller") {
            otaUploadError = "Query parameter cp must be 'display' or 'controller'";
        } else if (cp == "controller" &&
                   !controller->getClientController()->getOtaSender()->isLinkUp()) {
            otaUploadError = "Controller link is down; connect controller before staging firmware";
            otaUploadStatus = 409;
        } else if (total == 0 || len == 0 || data[0] != ESP_IMAGE_HEADER_MAGIC) {
            otaUploadError = "Invalid ESP32 firmware image (missing 0xE9 magic)";
        } else if (!controller->tryReserveLocalOta()) {
            otaUploadError = "Process or autotune active; cannot reserve local OTA";
            otaUploadStatus = 409;
        } else {
            otaUploadReserved = true;
            if (cp == "display") {
                otaUploadPartition = esp_ota_get_next_update_partition(nullptr);
                if (otaUploadPartition == nullptr) {
                    otaUploadError = "No OTA partition available";
                    otaUploadStatus = 500;
                } else {
                    const esp_err_t err = esp_ota_begin(otaUploadPartition, OTA_WITH_SEQUENTIAL_WRITES, &otaUploadHandle);
                    if (err != ESP_OK) {
                        otaUploadError = String("esp_ota_begin failed: ") + esp_err_to_name(err);
                        otaUploadStatus = 500;
                        otaUploadHandle = 0;
                    }
                }
            } else {
                LittleFS.remove("/board-firmware.bin.tmp");
                otaUploadFile = LittleFS.open("/board-firmware.bin.tmp", FILE_WRITE, true);
                if (!otaUploadFile) {
                    otaUploadError = "Could not open LittleFS staging file";
                    otaUploadStatus = 500;
                }
            }
        }
    }

    if (request != otaUploadRequest || !otaUploadError.isEmpty())
        return;

    if (otaUploadComponent == "display") {
        if (otaUploadHandle == 0)
            return;
        const esp_err_t err = esp_ota_write(otaUploadHandle, data, len);
        if (err != ESP_OK) {
            otaUploadError = String("esp_ota_write failed: ") + esp_err_to_name(err);
            otaUploadStatus = 500;
            esp_ota_abort(otaUploadHandle);
            otaUploadHandle = 0;
            return;
        }
        if (index + len == total) {
            const esp_err_t endErr = esp_ota_end(otaUploadHandle);
            otaUploadHandle = 0;
            if (endErr != ESP_OK) {
                otaUploadError = String("Image verification failed: ") + esp_err_to_name(endErr);
                return;
            }
            ESP_LOGI("WebUIPlugin", "Local display OTA staged (%u bytes) on %s", static_cast<unsigned>(total),
                     otaUploadPartition->label);
        }
    } else {
        if (!otaUploadFile)
            return;
        if (otaUploadFile.write(data, len) != len) {
            otaUploadError = "LittleFS write failed";
            otaUploadStatus = 500;
            otaUploadFile.close();
            LittleFS.remove("/board-firmware.bin.tmp");
            return;
        }
        if (index + len == total) {
            otaUploadFile.close();
            LittleFS.remove(CONTROLLER_FIRMWARE_PATH);
            if (!LittleFS.rename("/board-firmware.bin.tmp", CONTROLLER_FIRMWARE_PATH)) {
                otaUploadError = "Could not finalize staged controller image";
                otaUploadStatus = 500;
                LittleFS.remove("/board-firmware.bin.tmp");
                return;
            }
            otaUploadPromotedControllerFile = true;
            ESP_LOGI("WebUIPlugin", "Local controller OTA staged (%u bytes) at %s", static_cast<unsigned>(total),
                     CONTROLLER_FIRMWARE_PATH);
        }
    }
#endif
}

void WebUIPlugin::handleLocalOtaUpload(AsyncWebServerRequest *request) {
#ifdef GAGGIMATE_SIM
    if (!controller->getSettings().isLocalOtaEnabled()) {
        request->send(403, "application/json", "{\"error\":\"Local firmware upload is disabled\"}");
        return;
    }
    request->send(501, "application/json", "{\"error\":\"Local firmware upload is not available in simulator\"}");
    return;
#else
#ifdef GAGGIMATE_HEADLESS
    request->send(403, "application/json",
                  "{\"error\":\"Local firmware upload requires on-device confirmation, unavailable on headless builds\"}");
    return;
#endif
    auto rejectedIt = std::find(otaUploadRejectedRequests.begin(), otaUploadRejectedRequests.end(), request);
    if (rejectedIt != otaUploadRejectedRequests.end()) {
        otaUploadRejectedRequests.erase(rejectedIt);
        request->send(409, "application/json", "{\"error\":\"Upload already in progress\"}");
        return;
    }
    if (otaUploadRequest != nullptr && request != otaUploadRequest) {
        request->send(409, "application/json", "{\"error\":\"Upload already in progress\"}");
        return;
    }
    if (!controller->getSettings().isLocalOtaEnabled()) {
        if (request == otaUploadRequest) {
            cleanupLocalOtaUpload(true);
        }
        request->send(403, "application/json", "{\"error\":\"Local firmware upload is disabled\"}");
        return;
    }
    if (request != otaUploadRequest) {
        request->send(400, "application/json", "{\"error\":\"Empty or missing firmware body\"}");
        return;
    }
    otaUploadRequest = nullptr;
    if (otaUploadHandle != 0) {
        esp_ota_abort(otaUploadHandle);
        otaUploadHandle = 0;
        otaUploadError = "Incomplete display firmware upload";
        otaUploadStatus = 400;
    }
    if (otaUploadFile) {
        otaUploadFile.close();
        LittleFS.remove("/board-firmware.bin.tmp");
        otaUploadError = "Incomplete controller firmware upload";
        otaUploadStatus = 400;
    }
    if (!otaUploadError.isEmpty()) {
        releaseLocalOtaReservation();
        otaUploadPartition = nullptr;
        otaUploadComponent = "";
        JsonDocument errDoc(&psramAllocator);
        errDoc["error"] = otaUploadError;
        String body;
        serializeJson(errDoc, body);
        request->send(otaUploadStatus, "application/json", body);
        otaUploadError = "";
        otaUploadStatus = 400;
        return;
    }
    if (!controller->getSettings().isLocalOtaEnabled()) {
        cleanupLocalOtaUpload(true);
        request->send(403, "application/json", "{\"error\":\"Local firmware upload is disabled\"}");
        return;
    }
    if (otaUploadComponent == "display") {
        localOtaUploadPendingConfirm = true;
        pluginManager->trigger("ota:local:confirm:request", "message", "Flash display firmware and restart?");
        otaUploadError = "";
        otaUploadStatus = 400;
        request->send(202, "application/json",
                       "{\"ok\":true,\"component\":\"display\",\"status\":\"awaiting_confirmation\"}");
    } else {
        localOtaUploadPendingConfirm = true;
        pluginManager->trigger("ota:local:confirm:request", "message", "Flash controller firmware over the controller link?");
        otaUploadError = "";
        otaUploadStatus = 400;
        request->send(202, "application/json",
                       "{\"ok\":true,\"component\":\"controller\",\"status\":\"awaiting_confirmation\"}");
    }
#endif
}

void WebUIPlugin::releaseLocalOtaReservation() {
    if (otaUploadReserved) {
        controller->setLocalOtaReserved(false);
        otaUploadReserved = false;
    }
}

void WebUIPlugin::cleanupLocalOtaUpload(bool removeControllerStagingFile) {
#ifndef GAGGIMATE_SIM
    if (otaUploadHandle != 0) {
        esp_ota_abort(otaUploadHandle);
        otaUploadHandle = 0;
    }
    if (otaUploadComponent == "display") {
        const esp_partition_t *running = esp_ota_get_running_partition();
        if (running != nullptr) {
            esp_ota_set_boot_partition(running);
        }
    }
    otaUploadPartition = nullptr;
#endif
    if (otaUploadFile) {
        otaUploadFile.close();
    }
    if (removeControllerStagingFile) {
        LittleFS.remove("/board-firmware.bin.tmp");
#ifndef GAGGIMATE_SIM
        if (otaUploadPromotedControllerFile) {
            LittleFS.remove(CONTROLLER_FIRMWARE_PATH);
        }
#endif
    }
    otaUploadPromotedControllerFile = false;
    otaUploadRequest = nullptr;
    otaUploadError = "";
    otaUploadStatus = 400;
    otaUploadComponent = "";
    releaseLocalOtaReservation();
}

void WebUIPlugin::handleLocalOtaConfirm() {
    if (localOtaEnablePending) {
        localOtaEnablePending = false;
        localOtaEnablePendingAt = 0;
        Settings &settings = controller->getSettings();
        settings.setLocalOtaEnabled(true);
        if (!settings.save(true)) {
            settings.setLocalOtaEnabled(false);
            ESP_LOGE("WebUIPlugin", "Could not save local firmware upload enable setting");
            pluginManager->trigger("ota:local:confirm:cancel");
            return;
        }
        pluginManager->trigger("settings:changed");
    }
    if (localOtaUploadPendingConfirm) {
        localOtaUploadPendingConfirm = false;
        if (otaUploadComponent == "display") {
#ifndef GAGGIMATE_SIM
            if (otaUploadPartition == nullptr) {
                ESP_LOGE("WebUIPlugin", "No display OTA partition available for confirmation");
                cleanupLocalOtaUpload(true);
                updateOTAProgress(PHASE_FAILED, 0);
                return;
            }
            const esp_err_t bootErr = esp_ota_set_boot_partition(otaUploadPartition);
            if (bootErr != ESP_OK) {
                ESP_LOGE("WebUIPlugin", "Could not select display boot partition: %s", esp_err_to_name(bootErr));
                cleanupLocalOtaUpload(true);
                updateOTAProgress(PHASE_FAILED, 0);
                return;
            }
#endif
            pendingRestartAt = millis() + 400;
        } else {
            localControllerOtaPending = true;
        }
    }
}

void WebUIPlugin::handleLocalOtaConfirmCancel() {
    if (localOtaEnablePending) {
        localOtaEnablePending = false;
        localOtaEnablePendingAt = 0;
    }
    if (localOtaUploadPendingConfirm) {
        localOtaUploadPendingConfirm = false;
        cleanupLocalOtaUpload(true);
    }
}
