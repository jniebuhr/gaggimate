#include "CleaningSchedulePlugin.h"
#include <display/core/Controller.h>
#include <display/core/ProfileManager.h>
#include <display/core/process/BrewProcess.h>
#include <display/plugins/WebSocketHandler.h>
#include <time.h>

namespace {
constexpr unsigned long CHECK_INTERVAL_MS = 60000;
constexpr unsigned long SECONDS_PER_DAY = 24UL * 60UL * 60UL;
constexpr time_t MIN_VALID_TIME = 1700000000; // before this the clock has not been synced yet

unsigned long nowSeconds() {
    const time_t now = time(nullptr);
    return now >= MIN_VALID_TIME ? static_cast<unsigned long>(now) : 0;
}

bool isDue(unsigned long lastTime, unsigned long intervalSeconds, int shotsSince, int intervalShots) {
    if (intervalShots > 0 && shotsSince >= intervalShots)
        return true;
    const unsigned long now = nowSeconds();
    return intervalSeconds > 0 && lastTime > 0 && now > lastTime && now - lastTime >= intervalSeconds;
}
} // namespace

void CleaningSchedulePlugin::setup(Controller *controller, PluginManager *pluginManager) {
    this->controller = controller;
    this->pluginManager = pluginManager;

    pluginManager->on("webui:ws:register",
                      [this](Event const &event) { registerWsHandlers(event.getPointer<WebSocketHandler>("ws")); });
    pluginManager->on("controller:brew:start", [this](Event const &) { onBrewStart(); });
    pluginManager->on("controller:brew:end", [this](Event const &) { onBrewEnd(); });
}

void CleaningSchedulePlugin::registerWsHandlers(WebSocketHandler *ws) {
    if (ws == nullptr)
        return;
    auto reply = [ws](uint32_t clientId, JsonDocument &request, const char *type, bool success) {
        JsonDocument resp;
        resp["tp"] = type;
        resp["rid"] = request["rid"];
        resp["success"] = success;
        ws->sendJson(clientId, resp);
    };
    ws->registerRequestHandler("req:cleaning:backflush:start", [this, ws, reply](uint32_t clientId, JsonDocument &request) {
        reply(clientId, request, "res:cleaning:backflush:start", startCleaning(BACKFLUSH_PROFILE_ID, ws->getOrigin(clientId)));
    });
    ws->registerRequestHandler("req:cleaning:descaling:start", [this, ws, reply](uint32_t clientId, JsonDocument &request) {
        reply(clientId, request, "res:cleaning:descaling:start", startCleaning(DESCALING_PROFILE_ID, ws->getOrigin(clientId)));
    });
    ws->registerRequestHandler("req:cleaning:backflush:complete", [this, reply](uint32_t clientId, JsonDocument &request) {
        completeBackflush();
        reply(clientId, request, "res:cleaning:backflush:complete", true);
    });
    ws->registerRequestHandler("req:cleaning:descaling:complete", [this, reply](uint32_t clientId, JsonDocument &request) {
        completeDescaling();
        reply(clientId, request, "res:cleaning:descaling:complete", true);
    });
}

// Start the schedules once the clock is synced and pull future timestamps (clock moved back) to now.
void CleaningSchedulePlugin::loop() {
    const unsigned long nowMs = millis();
    if (lastCheck != 0 && nowMs - lastCheck < CHECK_INTERVAL_MS)
        return;
    lastCheck = nowMs;
    const unsigned long now = nowSeconds();
    if (now == 0)
        return;
    Settings &settings = controller->getSettings();
    if (settings.getLastBackflushTime() == 0 || settings.getLastBackflushTime() > now)
        settings.setLastBackflushTime(now);
    if (settings.getLastDescalingTime() == 0 || settings.getLastDescalingTime() > now)
        settings.setLastDescalingTime(now);
}

bool CleaningSchedulePlugin::isBackflushDue(const Settings &settings) {
    return isDue(settings.getLastBackflushTime(), settings.getBackflushIntervalDays() * SECONDS_PER_DAY,
                 settings.getShotsSinceBackflush(), settings.getBackflushIntervalShots());
}

bool CleaningSchedulePlugin::isDescalingDue(const Settings &settings) {
    return isDue(settings.getLastDescalingTime(), settings.getDescalingIntervalWeeks() * 7 * SECONDS_PER_DAY,
                 settings.getShotsSinceDescaling(), settings.getDescalingIntervalShots());
}

// Selects the cleaning profile and starts it; error-level warnings still go through the brew confirmation.
bool CleaningSchedulePlugin::startCleaning(const char *profileId, ModeOrigin origin) {
    if (controller->isActive())
        return false;
    ESP_LOGI("CleaningSchedulePlugin", "Starting cleaning profile %s", profileId);
    if (!controller->getProfileManager()->selectProfile(profileId)) {
        ESP_LOGW("CleaningSchedulePlugin", "Cleaning profile %s could not be selected", profileId);
        return false;
    }
    controller->setMode(MODE_BREW, origin);
    controller->activate();
    return true;
}

void CleaningSchedulePlugin::completeBackflush() {
    Settings &settings = controller->getSettings();
    settings.setLastBackflushTime(nowSeconds());
    settings.setShotsSinceBackflush(0);
    ESP_LOGI("CleaningSchedulePlugin", "Backflush completed");
}

void CleaningSchedulePlugin::completeDescaling() {
    Settings &settings = controller->getSettings();
    settings.setLastDescalingTime(nowSeconds());
    settings.setShotsSinceDescaling(0);
    ESP_LOGI("CleaningSchedulePlugin", "Descaling completed");
}

// Starting a cleaning profile resets its schedule.
void CleaningSchedulePlugin::onBrewStart() {
    String profileId;
    {
        std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
        Process *current = controller->getProcess();
        if (current == nullptr || current->getType() != MODE_BREW)
            return;
        profileId = static_cast<BrewProcess *>(current)->profile.id;
    }
    if (profileId == BACKFLUSH_PROFILE_ID)
        completeBackflush();
    else if (profileId == DESCALING_PROFILE_ID)
        completeDescaling();
}

// Every non-utility brew counts as a shot.
void CleaningSchedulePlugin::onBrewEnd() {
    bool shot;
    {
        std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
        Process *last = controller->getLastProcess();
        shot = last != nullptr && last->getType() == MODE_BREW && !static_cast<BrewProcess *>(last)->isUtility();
    }
    if (!shot)
        return;
    Settings &settings = controller->getSettings();
    settings.setShotsSinceBackflush(settings.getShotsSinceBackflush() + 1);
    settings.setShotsSinceDescaling(settings.getShotsSinceDescaling() + 1);
}
