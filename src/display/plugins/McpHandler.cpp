#if !defined(GAGGIMATE_SIM) && !defined(GAGGIMATE_HEADLESS)
#include "McpHandler.h"
#include "BLEScalePlugin.h"
#include "CleaningSchedulePlugin.h"
#include "McpAccess.h"
#include "McpHistory.h"
#include "McpProfiles.h"
#include "McpProtocol.h"
#include "ShotHistoryPlugin.h"
#include <Preferences.h>
#include <WiFi.h>
#include <display/core/Controller.h>
#include <display/core/ProfileId.h>
#include <display/util/PsramAllocator.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <mbedtls/base64.h>
#include <version.h>

namespace {
constexpr size_t MaxBody = 4096;
// Only Mcp-Name can use the sentinel encoding; the tools have no x-mcp-header parameters.
String decodeName(const String &value) {
    if (!value.startsWith("=?base64?") || !value.endsWith("?="))
        return value;
    if (value.length() > MaxBody)
        return "";
    size_t written = 0;
    std::unique_ptr<unsigned char[]> buffer(new (std::nothrow) unsigned char[value.length()]);
    if (!buffer ||
        mbedtls_base64_decode(buffer.get(), value.length(), &written, reinterpret_cast<const unsigned char *>(value.c_str() + 9),
                              value.length() - 11) != 0 ||
        memchr(buffer.get(), 0, written))
        return "";
    return String(reinterpret_cast<const char *>(buffer.get()), written);
}

void reply(AsyncWebServerRequest *r, int status, JsonDocument &out) {
    if (out.overflowed())
        return r->send(503);
    auto response = r->beginResponseStream("application/json");
    response->setCode(status);
    response->addHeader("Cache-Control", "no-store");
    serializeJson(out, *response);
    r->send(response);
}
void maintenanceStatus(const Settings &settings, JsonObject data) {
    auto backflush = data["backflush"].to<JsonObject>();
    backflush["sinceEpochSec"] = settings.getLastBackflushTime();
    backflush["shotsSince"] = settings.getShotsSinceBackflush();
    backflush["intervalDays"] = settings.getBackflushIntervalDays();
    backflush["intervalShots"] = settings.getBackflushIntervalShots();
    backflush["due"] = CleaningSchedulePlugin::isBackflushDue(settings);
    auto descaling = data["descaling"].to<JsonObject>();
    descaling["sinceEpochSec"] = settings.getLastDescalingTime();
    descaling["shotsSince"] = settings.getShotsSinceDescaling();
    descaling["intervalWeeks"] = settings.getDescalingIntervalWeeks();
    descaling["intervalShots"] = settings.getDescalingIntervalShots();
    descaling["due"] = CleaningSchedulePlugin::isDescalingDue(settings);
}

void waterStatus(Controller *controller, bool tof, JsonObject water) {
    const bool binary = controller->hasTankSwitch();
    water["sensor"] = binary ? "switch" : tof ? "tof" : "none";
    const auto &settings = controller->getSettings();
    const bool calibrated = settings.getEmptyTankDistance() > settings.getFullTankDistance();
    const bool known = binary ? controller->hasTankLevelReading() : tof && calibrated && controller->hasFreshTofReading();
    water["available"] = known;
    if (!known)
        return;
    water["low"] = controller->isLowWaterLevel();
    if (!binary)
        water["percent"] = controller->getWaterLevel();
}

bool bluetoothStatus(Controller *controller, JsonObject ble) {
    const bool connected = BLEScales.isConnected();
    const bool bluetooth = connected && controller->isBluetoothScaleHealthy();
    ble["connected"] = connected;
    ble["available"] = bluetooth;
    if (connected && BLEScales.hasBatteryLevel()) {
        const auto battery = BLEScales.getBatteryLevel();
        if (battery != REMOTE_SCALES_BATTERY_UNKNOWN && battery <= 100)
            ble["batteryPercent"] = battery;
    }
    return bluetooth;
}

void scaleStatus(Controller *controller, JsonObject data) {
    const String source = controller->getActiveScaleSourceName();
    data["source"] = source;
    const bool bluetooth = bluetoothStatus(controller, data["bluetooth"].to<JsonObject>());
    auto hw = data["hardware"].to<JsonObject>();
    hw["supported"] = controller->getSystemInfo().capabilities.hwScale;
    const bool fresh = controller->isHardwareScaleHealthy();
    const bool first = fresh && controller->isHardwareScaleCell1Valid();
    const bool second = fresh && controller->isHardwareScaleCell2Valid();
    hw["cell1Valid"] = first;
    hw["cell2Valid"] = second;
    if (first)
        hw["cell1G"] = controller->getHardwareScaleCell1Weight();
    if (second)
        hw["cell2G"] = controller->getHardwareScaleCell2Weight();
    hw["available"] = first && second;
    if (source == "bluetooth" && bluetooth)
        data["weightG"] = controller->getBluetoothScaleWeight();
    if (source == "hardware" && first && second)
        data["weightG"] = controller->getHardwareScaleWeight();
    data["available"] = !data["weightG"].isNull();
}

void diagnostics(Controller *controller, JsonObject data) {
    data["uptimeMs"] = esp_timer_get_time() / 1000;
    data["freeHeapBytes"] = ESP.getFreeHeap();
    data["minFreeHeapBytes"] = ESP.getMinFreeHeap();
    data["largestHeapBlockBytes"] = ESP.getMaxAllocHeap();
    data["resetReason"] = static_cast<int>(esp_reset_reason());
    if (WiFi.isConnected())
        data["wifiRssiDbm"] = WiFi.RSSI();
    auto client = controller->getClientController();
    const auto link = client->getLinkType();
    data["controllerLink"] = link == LinkType::Uart ? "uart" : link == LinkType::Ble ? "ble" : "none";
    if (link == LinkType::Ble)
        data["controllerRssiDbm"] = client->getRssi();
    if (client->hasLatency())
        data["roundTripMs"] = client->getLatencyMs();
    data["retransmits"] = client->getRetransmits();
    const auto &warnings = controller->getWarnings();
    auto active = data["warnings"].to<JsonArray>();
    for (int i = 0; i < WARNING_TYPE_COUNT; ++i) {
        const auto type = static_cast<WarningType>(i);
        const bool error = warnings.isError(type);
        if (!error && !warnings.isWarn(type))
            continue;
        auto item = active.add<JsonObject>();
        item["key"] = WarningManager::key(type);
        item["label"] = WarningManager::label(type);
        item["severity"] = error ? "error" : "warning";
    }
}
} // namespace

McpHandler::McpHandler(Controller *controller) : controller(controller) {
    Preferences prefs;
    if (!prefs.begin("mcp", false))
        return;
    if (!prefs.isKey("token")) {
        ready = true;
        return;
    }
    const String record = prefs.getString("token", "");
    if (!mcp::readAccess({record.c_str(), record.length()}, writes))
        return;
    token = record.substring(0, 64);
    ready = token.length() == 64;
}

bool McpHandler::saveAccess(const String &next, bool writeAccess) {
    Preferences prefs;
    if (!prefs.begin("mcp", false))
        return false;
    if (next.isEmpty())
        return prefs.remove("token");
    const String record = next + (writeAccess ? "2" : "0");
    return record.length() == 65 && prefs.putString("token", record) == 65;
}

bool McpHandler::canHandle(AsyncWebServerRequest *r) const {
    // MCP clients also accept text/event-stream, which excludes them from AsyncCallbackWebHandler.
    return r->url() == "/mcp" || r->url() == "/api/mcp";
}
bool McpHandler::authorized(AsyncWebServerRequest *r) const {
    const auto &auth = r->header("Authorization");
    if (!ready || token.length() != 64 || auth.length() != 71 || !auth.startsWith("Bearer "))
        return false;
    return mcp::matchesKey(token.c_str(), auth.c_str() + 7);
}

static String generateKey() {
    uint8_t bytes[32];
    esp_fill_random(bytes, sizeof(bytes));
    constexpr char hex[] = "0123456789abcdef";
    String key;
    if (key.reserve(64)) {
        for (auto b : bytes) {
            key += hex[b >> 4];
            key += hex[b & 15];
        }
    }
    return key;
}

void McpHandler::configure(AsyncWebServerRequest *r) {
    JsonDocument out(&psramAllocator);
    if (r->method() == HTTP_POST) {
        const auto &action = r->header("X-MCP-Action");
        int status = mcp::checkAction(action.c_str(), !token.isEmpty());
        if (status != 200)
            return r->send(status);
        if (action == "reveal") {
            out["token"] = token;
            return reply(r, 200, out);
        }
        if (controller->isActive() || controller->isUpdating())
            return r->send(409);
        const bool issue = action == "enable" || action == "rotate";
        const bool disable = action == "disable";
        String next = issue ? generateKey() : token;
        if (disable)
            next.clear();
        else if (next.length() != 64)
            return r->send(503);
        if (!saveAccess(next, action == "unlock"))
            return r->send(503);
        token = std::move(next);
        writes = action == "unlock";
    } else if (r->method() != HTTP_GET)
        return r->send(405);
    out["writes"] = writes;
    out["enabled"] = !token.isEmpty();
    reply(r, 200, out);
}
void McpHandler::handleBody(AsyncWebServerRequest *r, uint8_t *data, size_t len, size_t index, size_t total) {
    if (r->url() != "/mcp" || !authorized(r) || !total || total > MaxBody || total != r->contentLength() || index > total ||
        len > total - index)
        return;
    // AsyncWebServer owns and frees this request-local allocation, including on disconnect.
    if (index == 0 && !r->_tempObject)
        r->_tempObject = calloc(1, total + 1);
    if (r->_tempObject)
        memcpy(static_cast<char *>(r->_tempObject) + index, data, len);
}
void McpHandler::handleRequest(AsyncWebServerRequest *r) {
    if (!ready || WiFi.status() != WL_CONNECTED)
        return r->send(503);
    String host = r->host();
    if (host.endsWith(":80"))
        host.remove(host.length() - 3);
    if (host != WiFi.localIP().toString() && !host.equalsIgnoreCase(controller->getSettings().getMdnsName() + ".local"))
        return r->send(403);
    if (!mcp::allowedOrigin(r->hasHeader("Origin"), r->header("Origin").c_str(), r->host().c_str()))
        return r->send(403);
    if (r->url() == "/api/mcp")
        return configure(r);
    if (token.isEmpty())
        return r->send(404);
    if (!authorized(r)) {
        auto response = r->beginResponse(401);
        response->addHeader("WWW-Authenticate", "Bearer");
        return r->send(response);
    }
    if (r->method() != HTTP_POST) {
        auto response = r->beginResponse(405);
        response->addHeader("Allow", "POST");
        return r->send(response);
    }
    if (!mcp::acceptsMcp(r->header("Accept").c_str()))
        return r->send(406);
    if (!r->contentType().equalsIgnoreCase("application/json"))
        return r->send(415);
    if (r->contentLength() > MaxBody)
        return r->send(413);
    if (!r->_tempObject || r->hasHeader("Transfer-Encoding"))
        return r->send(400);
    const auto &version = r->header("MCP-Protocol-Version");
    const String name = decodeName(r->header("Mcp-Name"));
    JsonDocument in(&psramAllocator), out(&psramAllocator);
    if (!mcp::parseBody(in, {static_cast<const char *>(r->_tempObject), r->contentLength()})) {
        out["jsonrpc"] = "2.0";
        return reply(r, mcp::error(out, -32700, "Parse error"), out);
    }
    int status = mcp::dispatch(
        in.as<JsonObjectConst>(), out,
        [this](const mcp::Tool &tool, JsonObjectConst args, JsonObject data) {
            auto now = esp_timer_get_time();
            if (now - windowStart >= 1000000) {
                windowStart = now;
                calls = 0;
            }
            if (calls >= 12)
                return static_cast<const char *>("Rate limit reached; retry after one second");
            ++calls;
            return invoke(tool, args, data);
        },
        {version.c_str(), r->header("Mcp-Method").c_str(), name.c_str()}, writes);
    if (status == 202)
        return r->send(202);
    reply(r, status, out);
}
const char *McpHandler::invoke(const mcp::Tool &tool, JsonObjectConst args, JsonObject data) {
    const char *name = tool.name;
    if (!strcmp(name, "get_settings")) {
        const auto &settings = controller->getSettings();
        data["temperatureOffsetC"] = settings.getTemperatureOffset();
        data["steamTargetC"] = settings.getTargetSteamTemp();
        data["waterTargetC"] = settings.getTargetWaterTemp();
        data["pressureOffset"] = settings.getPressureOffset();
        data["pressureScaling"] = settings.getPressureScaling();
        data["volumetricTarget"] = settings.isVolumetricTarget();
        auto scale = data["scale"].to<JsonObject>();
        scale["preferredSource"] = settings.getPreferredScaleSource();
        scale["sampleRateSps"] = settings.getHardwareScaleSampleRateSps();
        scale["idleAlpha"] = settings.getHardwareScaleIdleAlpha();
        scale["activeAlpha"] = settings.getHardwareScaleActiveAlpha();
        return nullptr;
    }
    if (!strcmp(name, "get_maintenance_status")) {
        maintenanceStatus(controller->getSettings(), data);
        return nullptr;
    }
    if (!strcmp(name, "get_scale_status")) {
        scaleStatus(controller, data);
        return nullptr;
    }
    if (!strcmp(name, "get_diagnostics")) {
        diagnostics(controller, data);
        return nullptr;
    }
    if (!strcmp(name, "get_machine_status")) {
        auto info = controller->getSystemInfo();
        data["displayVersion"] = BUILD_GIT_VERSION;
        data["controllerVersion"] = info.version;
        data["hardware"] = info.hardware;
        auto capabilities = data["capabilities"].to<JsonObject>();
        capabilities["pressure"] = info.capabilities.pressure;
        capabilities["dimming"] = info.capabilities.dimming;
        capabilities["volumetric"] = controller->isVolumetricAvailable();
        capabilities["gearpumpAddon"] = info.capabilities.hasAddon(7);
        auto addons = capabilities["addons"].to<JsonArray>();
        for (auto id : info.capabilities.addons)
            addons.add(id);
        capabilities["hardwareScale"] = info.capabilities.hwScale;
        capabilities["scaleAvailable"] = controller->isBluetoothScaleHealthy() || controller->isHardwareScaleHealthy();
        waterStatus(controller, info.capabilities.tof, data["water"].to<JsonObject>());
        data["mode"] = controller->getMode();
        data["busy"] = controller->isActive() || controller->isUpdating();
        data["temperatureC"] = controller->getCurrentTemp();
        data["pressureBar"] = controller->getCurrentPressure();
        data["activeProfile"] = controller->getSettings().getSelectedProfile();
        return nullptr;
    }
    if (controller->isActive() || controller->isUpdating())
        return "Machine busy";
    if (tool.group == mcp::Group::Profile)
        return mcp::profiles(controller, name, args, data);
    if (tool.group == mcp::Group::History)
        return mcp::history_detail::run(ShotHistory, name, args, data,
                                        [this]() { return controller->isActive() || controller->isUpdating(); });
    auto manager = controller->getProfileManager();
    if (!strcmp(name, "list_profiles")) {
        auto ids = manager->listProfiles();
        size_t offset = args["offset"] | 0U;
        auto list = data["profiles"].to<JsonArray>();
        while (offset < ids.size() && list.size() < 10) {
            const auto &id = ids[offset++];
            Profile profile{};
            if (!isValidProfileId({id.c_str(), id.length()}) || !manager->loadProfile(id, profile))
                continue;
            auto item = list.add<JsonObject>();
            item["id"] = id;
            item["label"] = profile.label;
            item["type"] = profile.type;
            item["selected"] = profile.selected;
            item["favorite"] = profile.favorite;
        }
        if (offset < ids.size())
            data["nextOffset"] = offset;
        return nullptr;
    }
    if (!strcmp(name, "get_profile")) {
        String id = args["id"] | "active";
        if (id == "active")
            id = controller->getSettings().getSelectedProfile();
        Profile profile;
        if (!isValidProfileId({id.c_str(), id.length()}) || !manager->loadProfile(id, profile))
            return "Profile unavailable";
        writeProfile(data, profile);
        return nullptr;
    }
    return "Unsupported tool";
}
#endif
