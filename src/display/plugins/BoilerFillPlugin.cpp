#include "BoilerFillPlugin.h"
#include <display/core/Controller.h>
#include <display/core/process/PressureFillProcess.h>
#include <display/core/process/PumpProcess.h>
#include <esp_log.h>

namespace {
constexpr const char *TAG = "BoilerFill";
constexpr uint32_t maxWaitMs = 10000; // Allow time for fresh telemetry, not a delayed refill minutes later.
} // namespace

bool BoilerFillPlugin::pressureFill() const {
    const auto &caps = controller->getSystemInfo().capabilities;
    return caps.pressure && !caps.dualBoiler;
}

bool BoilerFillPlugin::allowed() const {
    const int mode = controller->getMode();
    return (mode == MODE_BREW || mode == MODE_WATER) && controller->getSystemState() == SYSTEM_READY && controller->isReady() &&
           controller->getSettings().isBoilerFillActive() && controller->canSupplyFillWater();
}

void BoilerFillPlugin::fail(const char *reason) {
    ESP_LOGW(TAG, "Refill skipped: %s", reason);
    controller->getWarnings().setRefillFailed(true);
}

void BoilerFillPlugin::setup(Controller *machine, PluginManager *pluginManager) {
    controller = machine;
    pluginManager->on("controller:ready", [this](const Event &) {
        if (controller->getSettings().getStartupFillTime() > 0)
            pending = Request::Startup;
    });
    // A shot or flush supersedes any automatic fill still waiting for telemetry.
    pluginManager->on("controller:brew:start", [this](const Event &) { pending = Request::None; });
    pluginManager->on("controller:mode:change", [this](const Event &event) {
        const int next = event.getInt("value");
        if (next == MODE_STEAM) {
            pending = Request::None;
        } else if (controller->getMode() == MODE_STEAM && controller->getSettings().getSteamFillTime() > 0 &&
                   (next != MODE_STANDBY || pressureFill())) {
            pending = Request::AfterSteam;
        }
    });
}

void BoilerFillPlugin::loop() {
    Request request = pending.load();
    if (request == Request::None) {
        waiting = Request::None;
        return;
    }
    // Leave the request in place while waiting: a mode event can cancel or replace it.
    auto consume = [this, request]() mutable { return pending.compare_exchange_strong(request, Request::None); };
    const auto &settings = controller->getSettings();
    const bool startup = request == Request::Startup;
    const int duration = startup ? settings.getStartupFillTime() : settings.getSteamFillTime();
    if (!settings.isBoilerFillActive() || duration <= 0) {
        consume();
        return;
    }
    const int mode = controller->getMode();
    if (mode == MODE_STANDBY || mode == MODE_STEAM) {
        waiting = Request::None;
        return;
    }
    const uint32_t now = millis();
    if (waiting != request) {
        waiting = request;
        waitingSince = now;
    }
    const uint32_t elapsed = now - waitingSince;
    if (elapsed >= maxWaitMs) {
        if (consume())
            fail("wait expired");
        return;
    }
    if (controller->getSystemState() != SYSTEM_READY || !controller->isReady() || controller->isActive())
        return;
    if (!pressureFill()) {
        if (consume() && !controller->startProcess(new PumpProcess(duration)))
            fail("controller busy");
        return;
    }
    if (mode != MODE_BREW && mode != MODE_WATER)
        return;
    const FillSample sample = controller->getFillSample();
    if (!sample.valid(millis()) || !controller->canSupplyFillWater())
        return;
    // As with timed refills, start after steam exit. Passive cooling can outlast auto-standby.
    if (sample.skip(startup)) {
        consume();
        return;
    }
    if (!allowed() || !consume())
        return;
    using Result = PressureFillProcess::Result;
    auto report = [this](Result result) {
        const bool ok = result == Result::Target || result == Result::Plateau;
        controller->getWarnings().setRefillFailed(!ok);
        if (!ok)
            ESP_LOGW(TAG, "Pressure refill stopped (result %d)", static_cast<int>(result));
    };
    if (!controller->startProcess(new PressureFillProcess(
            sample, [this]() { return controller->getFillSample(); }, [this]() { return allowed(); }, report)))
        fail("controller busy");
}
