#include "Settings.h"
#include "MachineProfiles.h"

#include <algorithm>
#include <cmath>
#include <display/util/ColorConversion.h>
#include <memory>
#include <nvs.h>
#include <utility>

std::vector<AutoWakeupSchedule> parseAutoWakeupSchedules(const String &serialized) {
    std::vector<AutoWakeupSchedule> schedules;
    int start = 0;
    while (start < serialized.length()) {
        int end = serialized.indexOf(';', start);
        if (end == -1)
            end = serialized.length();
        const String entry = serialized.substring(start, end);
        start = end + 1;
        const int daysPos = entry.indexOf('|');
        if (daysPos == -1)
            continue;
        const int offPos = entry.indexOf('|', daysPos + 1);
        const String daysStr = offPos == -1 ? entry.substring(daysPos + 1) : entry.substring(daysPos + 1, offPos);
        AutoWakeupSchedule schedule;
        schedule.time = entry.substring(0, daysPos);
        if (offPos != -1)
            schedule.offTime = entry.substring(offPos + 1);
        if (daysStr.length() == 7) {
            for (int i = 0; i < 7; i++) {
                schedule.days[i] = (daysStr.charAt(i) == '1');
            }
        }
        schedules.push_back(schedule);
    }
    return schedules;
}

String serializeAutoWakeupSchedules(const std::vector<AutoWakeupSchedule> &schedules) {
    String serialized = "";
    for (size_t i = 0; i < schedules.size(); i++) {
        if (i > 0)
            serialized += ";";
        serialized += schedules[i].time + "|";
        for (int j = 0; j < 7; j++) {
            serialized += schedules[i].days[j] ? "1" : "0";
        }
        if (!schedules[i].offTime.isEmpty())
            serialized += "|" + schedules[i].offTime;
    }
    return serialized;
}

std::vector<AutoWakeupSchedule>
PreferencesCodec<std::vector<AutoWakeupSchedule>>::read(Preferences &prefs, const char *key,
                                                        const std::vector<AutoWakeupSchedule> &def) {
    std::vector<AutoWakeupSchedule> schedules = parseAutoWakeupSchedules(prefs.getString(key, ""));
    return schedules.empty() ? def : schedules;
}

void PreferencesCodec<std::vector<AutoWakeupSchedule>>::write(Preferences &prefs, const char *key,
                                                              const std::vector<AutoWakeupSchedule> &value) {
    prefs.putString(key, serializeAutoWakeupSchedules(value));
}

std::atomic<esp_err_t> MachineProfileSelectionCodec::lastError{ESP_OK};

String MachineProfileSelectionCodec::read(Preferences &prefs, const char *key, const String &def) {
    if (prefs.getType(key) != PT_BLOB)
        return prefs.getString(key, def); // Existing firmware stored a string.
    const size_t size = prefs.getBytesLength(key);
    if (size == 0 || size > 3501)
        return def;
    std::unique_ptr<char[]> bytes(new (std::nothrow) char[size]);
    if (!bytes || prefs.getBytes(key, bytes.get(), size) != size || bytes[size - 1] != '\0')
        return def;
    return String(bytes.get());
}

void MachineProfileSelectionCodec::write(Preferences &, const char *key, const String &value) {
    // Use the NVS API here to retain the precise error; Preferences only returns a byte count.
    nvs_handle_t handle;
    esp_err_t error = nvs_open(PREFERENCES_KEY, NVS_READWRITE, &handle);
    if (error == ESP_OK) {
        error = nvs_set_blob(handle, key, value.c_str(), value.length() + 1);
        if (error == ESP_OK)
            error = nvs_commit(handle);
        nvs_close(handle);
    }
    lastError = error;
}

String Settings::getSaveError() const {
    const esp_err_t error = MachineProfileSelectionCodec::lastError.load();
    return error == ESP_OK ? String("Settings storage readback failed")
                           : String("Machine profile storage: ") + esp_err_to_name(error);
}

bool Settings::setMachineProfileSelection(const String &value) {
    String reference;
    if (!machineProfileReference(value, reference))
        return false;
    machineProfileSelection.set(reference);
    return true;
}

Settings::Settings() {
    preferences.begin(PREFERENCES_KEY, true);
    for (auto *property : registry) {
        property->load(preferences);
    }
    // Copy the saved brew gains once when upgrading to separate steam tuning.
    if (steamPid.get().isEmpty()) {
        const String brewPid = pid.get();
        const int firstSeparator = brewPid.indexOf(',');
        const int secondSeparator = brewPid.indexOf(',', firstSeparator + 1);
        const int feedforwardSeparator = brewPid.indexOf(',', secondSeparator + 1);
        steamPid.set(feedforwardSeparator >= 0 ? brewPid.substring(0, feedforwardSeparator) : brewPid);
    }
    // Migrate an older full snapshot without reapplying any machine values.
    if (!setMachineProfileSelection(machineProfileSelection.get()))
        ESP_LOGW("MachineProfile", "Could not convert saved profile reference; keeping the existing selection");

    // Persist the initial copy, so later Cup scale edits remain independent.
    if (!preferences.isKey("sd_pf_scale")) {
        portafilterScale.initDefault("");
        portafilterScale.set(smartDoseScale.get());
    }

    if (preferences.isKey("pss") && preferences.getType("pss") == PT_U8) {
        preferredScaleSource.initDefault("");
        preferredScaleSource.set("auto");
        if (!preferences.isKey("sst"))
            persistentSteamState.set(preferences.getBool("pss", false));
    }
    if (!preferences.isKey("steam_mode")) {
        const bool independent = preferences.getBool("steam_ind", false);
        const bool remember = preferences.getBool("rss", false);
        defaultSteamMode.set(independent ? (remember ? 2 : 0) : 1);
        defaultSteamMode.persist();
    }
    // Legacy migrations: derive defaults for keys that were never persisted
    if (!preferences.isKey("sg_m")) {
        smartGrindMode.initDefault(smartGrindToggle.get() ? 1 : 0);
    }
    sunriseR = preferences.getInt("sr_r", 0);
    sunriseG = preferences.getInt("sr_g", 250);
    sunriseB = preferences.getInt("sr_b", 150);
    sunriseW = preferences.getInt("sr_w", 255);
    if (!preferences.isKey("sr_i")) {
        sunriseIdle.initDefault(ColorConversion::toHex(sunriseR, sunriseG, sunriseB, sunriseW));
    }
    // Installs from before the setup wizard already generated an AP password; don't send them through it
    const bool setupKnown = preferences.isKey("setup_ok");
    const bool legacyInstall = !setupKnown && preferences.isKey("wap");
    preferences.end();
    logMachineProfile("Loaded", machineProfileSelection.get());
    if (legacyInstall) {
        setupDone.set(true);
    } else if (!setupKnown) {
        setupDone.persist(); // record "not done" now, or the AP password saved this boot reads as a legacy install next boot
    }

    xTaskCreate(loopTask, "Settings::loop", configMINIMAL_STACK_SIZE * 6, this, 1, &taskHandle);
}

void Settings::batchUpdate(const SettingsCallback &callback) {
    // Changed properties mark themselves dirty; the next flush writes them in one NVS session
    callback(this);
}

bool Settings::save(bool noDelay) { return !noDelay || doSave(); }

void Settings::setTargetSteamTemp(const int target_steam_temp) { targetSteamTemp.set(target_steam_temp); }

void Settings::setTargetWaterTemp(const int target_water_temp) { targetWaterTemp.set(target_water_temp); }

void Settings::setTemperatureOffset(const int temperature_offset) { temperatureOffset.set(temperature_offset); }

void Settings::setPressureOffset(const float pressure_offset) { pressureOffset.set(pressure_offset); }

void Settings::setPressureOffsetFlowDerived(const bool flow_derived) { pressureOffsetFlowDerived.set(flow_derived); }

void Settings::setValveCalP1(const float p1) { valveCalP1.set(p1); }

void Settings::setValveCalF1(const float f1) { valveCalF1.set(f1); }

void Settings::setValveCalP2(const float p2) { valveCalP2.set(p2); }

void Settings::setValveCalF2(const float f2) { valveCalF2.set(f2); }

void Settings::setValveCalPMax(const float pMax) { valveCalPMax.set(pMax); }

void Settings::setValveCalFMax(const float fMax) { valveCalFMax.set(fMax); }

void Settings::setPressureScaling(const float pressure_scaling) { pressureScaling.set(pressure_scaling); }

void Settings::setScaleFactors(float scale_factor_1, float scale_factor_2) {
    scaleFactor1.set(scale_factor_1);
    scaleFactor2.set(scale_factor_2);
}

void Settings::setHardwareScaleConfiguration(uint16_t sample_rate_sps, float idle_alpha, float active_alpha) {
    hardwareScaleSampleRateSps.set((sample_rate_sps == 10 || sample_rate_sps == 80) ? sample_rate_sps
                                                                                    : DEFAULT_HARDWARE_SCALE_SAMPLE_RATE_SPS);
    hardwareScaleIdleAlpha.set(
        std::isfinite(idle_alpha) && idle_alpha > 0.0f && idle_alpha <= 1.0f ? idle_alpha : DEFAULT_HARDWARE_SCALE_IDLE_ALPHA);
    hardwareScaleActiveAlpha.set(std::isfinite(active_alpha) && active_alpha > 0.0f && active_alpha <= 1.0f
                                     ? active_alpha
                                     : DEFAULT_HARDWARE_SCALE_ACTIVE_ALPHA);
}

void Settings::setPreferredScaleSource(const String &scaleSource) {
    if (scaleSource == "hardware" || scaleSource == "bluetooth" || scaleSource == "auto") {
        preferredScaleSource.set(scaleSource);
    }
}

void Settings::setTargetGrindVolume(double target_grind_volume) { targetGrindVolume.set(target_grind_volume); }

void Settings::setTargetGrindDuration(const int target_duration) { targetGrindDuration.set(target_duration); }

void Settings::setBrewDelay(double brew_Delay) { brewDelay.set(std::clamp(brew_Delay, 0.0, 4000.0)); }

void Settings::setGrindDelay(double grind_Delay) { grindDelay.set(std::clamp(grind_Delay, 0.0, 4000.0)); }

void Settings::setDelayAdjust(bool delay_adjust) { delayAdjust.set(delay_adjust); }

void Settings::setStartupMode(const int startup_mode) { startupMode.set(startup_mode); }

void Settings::setStandbyTimeout(int standby_timeout) { standbyTimeout.set(standby_timeout); }

void Settings::setPid(const String &pid) { this->pid.set(pid); }

void Settings::setSteamPid(const String &pid) { steamPid.set(pid); }

void Settings::setHeaterCoordinationEnabled(bool enabled) { heaterCoordinationEnabled.set(enabled); }

void Settings::setHeaterHandoverMs(int handoverMs) {
    heaterHandoverMs.set(std::clamp(handoverMs, MIN_HEATER_HANDOVER_MS, MAX_HEATER_HANDOVER_MS));
}

void Settings::setPumpModelCoeffs(const String &pumpModelCoeffs) { this->pumpModelCoeffs.set(pumpModelCoeffs); }

void Settings::setPumpSlipCoeffs(const String &pumpSlipCoeffs) { this->pumpSlipCoeffs.set(pumpSlipCoeffs); }

void Settings::setWifiSsid(const String &wifiSsid) { this->wifiSsid.set(wifiSsid); }

void Settings::setWifiPassword(const String &wifiPassword) { this->wifiPassword.set(wifiPassword); }

void Settings::setWifiApPassword(const String &wifiApPassword) { this->wifiApPassword.set(wifiApPassword); }

void Settings::setMdnsName(const String &mdnsName) { this->mdnsName.set(mdnsName); }

void Settings::setHomekit(const bool homekit) { this->homekit.set(homekit); }

void Settings::setVolumetricTarget(bool volumetric_target) { volumetricTarget.set(volumetric_target); }

void Settings::setOTAChannel(const String &otaChannel) { this->otaChannel.set(otaChannel); }

void Settings::setSavedScale(const String &savedScale) { this->savedScale.set(savedScale); }

void Settings::setSavedScaleName(const String &savedScaleName) { this->savedScaleName.set(savedScaleName); }

void Settings::setBoilerFillActive(bool boiler_fill_active) { boilerFillActive.set(boiler_fill_active); }

void Settings::setStartupFillTime(int startup_fill_time) { startupFillTime.set(startup_fill_time); }

void Settings::setSteamFillTime(int steam_fill_time) { steamFillTime.set(steam_fill_time); }

void Settings::setStartupFillTrigger(int startup_fill_trigger) { startupFillTrigger.set(startup_fill_trigger); }

void Settings::setStartupFillPressure(float startup_fill_pressure) { startupFillPressure.set(startup_fill_pressure); }

void Settings::setSteamFillPressure(float steam_fill_pressure) { steamFillPressure.set(steam_fill_pressure); }

void Settings::setStartupFillProfile(const String &startup_fill_profile) { startupFillProfile.set(startup_fill_profile); }

void Settings::setSteamFillProfile(const String &steam_fill_profile) { steamFillProfile.set(steam_fill_profile); }

void Settings::setSmartGrindActive(bool smart_grind_active) { smartGrindActive.set(smart_grind_active); }

void Settings::setSetupDone(bool setup_done) { setupDone.set(setup_done); }

void Settings::setMahlkonigActive(bool mahlkonig_active) { mahlkonigActive.set(mahlkonig_active); }

void Settings::setMahlkonigRecipeProfiles(String profiles) { mahlkonigRecipeProfiles.set(profiles); }

void Settings::setMahlkonigRealStatus(bool mahlkonig_real_status) { mahlkonigRealStatus.set(mahlkonig_real_status); }

void Settings::setSmartGrindIp(String smart_grind_ip) { smartGrindIp.set(smart_grind_ip); }

void Settings::setSmartGrindMode(int smart_grind_mode) { smartGrindMode.set(smart_grind_mode); }

void Settings::setHomeAssistant(const bool homeAssistant) { this->homeAssistant.set(homeAssistant); }

void Settings::setHomeAssistantIP(const String &homeAssistantIP) { this->homeAssistantIP.set(homeAssistantIP); }

void Settings::setHomeAssistantPort(const int homeAssistantPort) { this->homeAssistantPort.set(homeAssistantPort); }

void Settings::setHomeAssistantTopic(const String &homeAssistantTopic) { this->homeAssistantTopic.set(homeAssistantTopic); }

void Settings::setHomeAssistantUser(const String &homeAssistantUser) { this->homeAssistantUser.set(homeAssistantUser); }

void Settings::setHomeAssistantPassword(const String &homeAssistantPassword) {
    this->homeAssistantPassword.set(homeAssistantPassword);
}

void Settings::setMomentaryButtons(bool momentary_buttons) { momentaryButtons.set(momentary_buttons); }

void Settings::setFlushDuration(int seconds) { flushDuration.set(std::clamp(seconds, 0, MAX_FLUSH_DURATION_S)); }

// Clamp to the WarningLevel range so a bad web value can't leave a warning in an undefined state.
static int clampWarningLevel(int level) {
    return level < WARNING_LEVEL_IGNORE ? WARNING_LEVEL_IGNORE : (level > WARNING_LEVEL_ERROR ? WARNING_LEVEL_ERROR : level);
}

void Settings::setWarnWaterLevel(int level) { warnWaterLevel.set(clampWarningLevel(level)); }

void Settings::setWarnFlush(int level) { warnFlush.set(clampWarningLevel(level)); }

void Settings::setWarnSteamSwitch(int level) { warnSteamSwitch.set(clampWarningLevel(level)); }

void Settings::setWarnScaleConnected(int level) { warnScaleConnected.set(clampWarningLevel(level)); }

void Settings::setWarnScaleBattery(int level) { warnScaleBattery.set(clampWarningLevel(level)); }

void Settings::setWarnTemperature(int level) { warnTemperature.set(clampWarningLevel(level)); }

void Settings::setWarnBackflush(int level) { warnBackflush.set(clampWarningLevel(level)); }

void Settings::setWarnDescaling(int level) { warnDescaling.set(clampWarningLevel(level)); }

void Settings::setBackflushIntervalDays(int days) { backflushIntervalDays.set(std::max(0, days)); }

void Settings::setBackflushIntervalShots(int shots) { backflushIntervalShots.set(std::max(0, shots)); }

void Settings::setDescalingIntervalWeeks(int weeks) { descalingIntervalWeeks.set(std::max(0, weeks)); }

void Settings::setDescalingIntervalShots(int shots) { descalingIntervalShots.set(std::max(0, shots)); }

void Settings::setLastBackflushTime(unsigned long time) { lastBackflushTime.set(time); }

void Settings::setLastDescalingTime(unsigned long time) { lastDescalingTime.set(time); }

void Settings::setShotsSinceBackflush(int shots) { shotsSinceBackflush.set(std::max(0, shots)); }

void Settings::setShotsSinceDescaling(int shots) { shotsSinceDescaling.set(std::max(0, shots)); }

void Settings::setTimezone(String timezone) { this->timezone.set(timezone); }

void Settings::setClockFormat(bool clock_24h_format) { clock24hFormat.set(clock_24h_format); }

void Settings::setSelectedProfile(String selected_profile) { selectedProfile.set(selected_profile); }

void Settings::setManualTemperature(float temperature) { manualTemperature.set(temperature); }

void Settings::setManualWeight(float weight) { manualWeight.set(weight); }

void Settings::setStartupProfile(String startup_profile) { startupProfile.set(startup_profile); }

void Settings::setFavoritedProfiles(const std::vector<String> &favorited_profiles) { favoritedProfiles.set(favorited_profiles); }

void Settings::addFavoritedProfile(String profile) {
    std::vector<String> profiles = favoritedProfiles.get();
    if (std::find(profiles.begin(), profiles.end(), profile) != profiles.end()) {
        return;
    }
    profiles.emplace_back(std::move(profile));
    favoritedProfiles.set(profiles);
}

void Settings::removeFavoritedProfile(String profile) {
    std::vector<String> profiles = favoritedProfiles.get();
    profiles.erase(std::remove(profiles.begin(), profiles.end(), profile), profiles.end());
    favoritedProfiles.set(profiles);
}

void Settings::setProfileOrder(std::vector<String> profile_order) {
    std::vector<String> cleaned;
    cleaned.reserve(profile_order.size());
    for (auto &id : profile_order) {
        if (id.isEmpty())
            continue;
        if (std::find(cleaned.begin(), cleaned.end(), id) == cleaned.end()) {
            cleaned.emplace_back(std::move(id));
        }
    }

    profileOrder.set(cleaned);
}

void Settings::setMainBrightness(int main_brightness) { mainBrightness.set(main_brightness); }

void Settings::setStandbyBrightness(int standby_brightness) { standbyBrightness.set(standby_brightness); }

void Settings::setStandbyBrightnessTimeout(int standby_brightness_timeout) {
    standbyBrightnessTimeout.set(standby_brightness_timeout);
}

void Settings::setWifiApTimeout(int timeout) { wifiApTimeout.set(timeout); }

void Settings::setSteamPumpPercentage(float steam_pump_percentage) { steamPumpPercentage.set(steam_pump_percentage); }

void Settings::setSteamPumpCutoff(float steam_pump_cutoff) { steamPumpCutoff.set(steam_pump_cutoff); }

void Settings::setThemeMode(int theme_mode) { themeMode.set(theme_mode); }

void Settings::setStatusDisplayMode(int status_display_mode) { statusDisplayMode.set(status_display_mode); }

void Settings::setHistoryIndex(int history_index) { historyIndex.set(history_index); }

void Settings::setSunriseR(int sunrise_r) { sunriseR = sunrise_r; }

void Settings::setSunriseG(int sunrise_g) { sunriseG = sunrise_g; }

void Settings::setSunriseB(int sunrise_b) { sunriseB = sunrise_b; }

void Settings::setSunriseW(int sunrise_w) { sunriseW = sunrise_w; }

void Settings::setSunriseIdle(String hexColor) { sunriseIdle.set(hexColor); }

void Settings::setSunriseActive(String hexColor) { sunriseActive.set(hexColor); }

void Settings::setSunriseFinished(String hexColor) { sunriseFinished.set(hexColor); }

void Settings::setSunriseError(String hexColor) { sunriseError.set(hexColor); }

void Settings::setSunriseExtBrightness(int sunrise_ext_brightness) { sunriseExtBrightness.set(sunrise_ext_brightness); }

void Settings::setEmptyTankDistance(int empty_tank_distance) { emptyTankDistance.set(empty_tank_distance); }

void Settings::setFullTankDistance(int full_tank_distance) { fullTankDistance.set(full_tank_distance); }

void Settings::setAltRelayFunction(int alt_relay_function) { altRelayFunction.set(alt_relay_function); }

void Settings::setAutoWakeupEnabled(bool enabled) { autowakeupEnabled.set(enabled); }

void Settings::setAutoWakeupSchedules(const std::vector<AutoWakeupSchedule> &schedules) { autowakeupSchedules.set(schedules); }

void Settings::setButtonBehavior(int index, String behavior) {
    std::vector<String> behaviors = buttonBehavior.get();
    if (index < 0 || index >= behaviors.size()) {
        return;
    }
    behaviors[index] = std::move(behavior);
    buttonBehavior.set(behaviors);
}

void Settings::setButtonBehaviorList(const std::vector<String> &behavior_list) { buttonBehavior.set(behavior_list); }

void Settings::setCommutationGain(float commutation_gain) { commutationGain.set(commutation_gain); }

void Settings::setConvergenceGain(float convergence_gain) { convergenceGain.set(convergence_gain); }

void Settings::setIntegralGain(float integral_gain) { integralGain.set(integral_gain); }

void Settings::setMaxPumpPower(float max_pump_power) { maxPumpPower.set(max_pump_power); }

void Settings::setMinPumpPower(float min_pump_power) { minPumpPower.set(std::clamp(min_pump_power, 0.0f, 1.0f)); }

bool Settings::doSave() {
    // The periodic task and immediate WebUI saves share one Preferences handle.
    std::lock_guard<std::mutex> lock(saveMutex);
    if (std::none_of(registry.begin(), registry.end(), [](const PropertyBase *property) { return property->isDirty(); })) {
        return true;
    }
    ESP_LOGI("Settings", "Saving changed settings");
    if (!preferences.begin(PREFERENCES_KEY, false)) {
        ESP_LOGE("Settings", "Could not open settings storage");
        return false;
    }
    const bool profileChanged = machineProfileSelection.isDirty();
    for (auto *property : registry) {
        property->store(preferences);
    }
    const bool profileSaved =
        !profileChanged || (preferences.isKey("mc_profile") &&
                            MachineProfileSelectionCodec::read(preferences, "mc_profile", "") == machineProfileSelection.get());
    if (!profileSaved) {
        // Property::store clears dirty before writing; keep a failed snapshot pending.
        machineProfileSelection.persist();
        ESP_LOGE("Settings", "Could not persist machine profile selection (free NVS entries: %u)",
                 static_cast<unsigned>(preferences.freeEntries()));
    }
    preferences.end();
    if (profileChanged && profileSaved)
        logMachineProfile("Selected", machineProfileSelection.get());
    return profileSaved;
}

[[noreturn]] void Settings::loopTask(void *arg) {
    auto *settings = static_cast<Settings *>(arg);
    while (true) {
        settings->doSave();
        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }
}

void Settings::setPersistentSteamState(bool enabled) {
    persistentSteamState.set(enabled);
    save(true);
}

gm::MachineHardwareSettings Settings::getMachineHardware() const {
    auto value = defaultMachineHardware();
    if (ntcBrewNominalResistance.get() > 0)
        value.ntc_brew_nominal_resistance = ntcBrewNominalResistance.get();
    if (ntcBrewSeriesResistance.get() > 0)
        value.ntc_brew_series_resistance = ntcBrewSeriesResistance.get();
    if (ntcBrewSupplyVoltage.get() > 0)
        value.ntc_brew_supply_voltage = ntcBrewSupplyVoltage.get();
    if (ntcBrewBeta.get() > 0)
        value.ntc_brew_beta = ntcBrewBeta.get();
    if (ntcSteamNominalResistance.get() > 0)
        value.ntc_steam_nominal_resistance = ntcSteamNominalResistance.get();
    if (ntcSteamSeriesResistance.get() > 0)
        value.ntc_steam_series_resistance = ntcSteamSeriesResistance.get();
    if (ntcSteamSupplyVoltage.get() > 0)
        value.ntc_steam_supply_voltage = ntcSteamSupplyVoltage.get();
    if (ntcSteamBeta.get() > 0)
        value.ntc_steam_beta = ntcSteamBeta.get();
    value.tank_level_enabled = tankLevelEnabled.get();
    value.steam_level_enabled = steamLevelEnabled.get();
    value.steam_level_debounce_checks = steamLevelDebounceChecks.get();
    return value;
}
