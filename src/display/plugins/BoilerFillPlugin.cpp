#include "BoilerFillPlugin.h"
#include <WiFi.h>
#include <display/core/Controller.h>
#include <display/core/Event.h>
#include <display/core/process/PumpProcess.h>

// Lets the mode change and its screen switch finish before the refill starts.
constexpr unsigned long REFILL_DELAY_MS = 500;

void BoilerFillPlugin::setup(Controller *controller, PluginManager *pluginManager) {
    this->controller = controller;
    pluginManager->on("controller:ready", [this](Event const &) {
        if (this->controller->getSettings().getStartupFillTrigger() == FILL_ON_BOOT)
            request(Refill::STARTUP);
    });
    pluginManager->on("controller:mode:change", [this](Event const &event) {
        const int oldMode = this->controller->getMode();
        const int newMode = event.getInt("value");
        if (newMode == MODE_STANDBY) {
            if (oldMode != MODE_STANDBY)
                pending = Refill::NONE;
        } else if (oldMode == MODE_STANDBY) {
            if (this->controller->getSettings().getStartupFillTrigger() == FILL_ON_WAKEUP)
                request(Refill::STARTUP);
        } else if (oldMode == MODE_STEAM && newMode != MODE_STEAM) {
            request(Refill::STEAM);
        }
    });
}

// Events arrive on several tasks; loop() starts the refill so profiles are read on the main loop.
void BoilerFillPlugin::request(Refill refill) {
    requestedAt = millis();
    pending = refill;
}

void BoilerFillPlugin::loop() {
    if (pending == Refill::NONE || millis() - requestedAt < REFILL_DELAY_MS)
        return;
    const Refill refill = pending.exchange(Refill::NONE);
    const Settings &settings = controller->getSettings();
    if (refill == Refill::STARTUP) {
        run(settings.getStartupFillTime(), settings.getStartupFillPressure(), settings.getStartupFillProfile());
    } else if (refill == Refill::STEAM) {
        run(settings.getSteamFillTime(), settings.getSteamFillPressure(), settings.getSteamFillProfile());
    }
}

void BoilerFillPlugin::run(int durationMs, float pressureLimit, const String &profileId) {
    if (!profileId.isEmpty()) {
        Profile profile{};
        if (controller->getProfileManager()->loadProfile(profileId, profile) && !profile.phases.empty()) {
            controller->runUtilityProfile(std::move(profile));
            return;
        }
        ESP_LOGW("BoilerFillPlugin", "Refill profile %s not available, running a simple refill", profileId.c_str());
    }
    controller->startProcess(new PumpProcess(durationMs, pressureLimit));
}
