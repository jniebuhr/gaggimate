#pragma once
#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>
#include <LedEffect.h>
#include <MachineHardwareSettings.h>
#include <Preferences.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <display/core/Property.h>
#include <display/core/constants.h>
#include <display/core/utils.h>
#include <esp_err.h>
#include <mutex>
#include <vector>

constexpr uint16_t DEFAULT_HARDWARE_SCALE_SAMPLE_RATE_SPS = 10;
constexpr float DEFAULT_HARDWARE_SCALE_IDLE_ALPHA = 0.80f;
constexpr float DEFAULT_HARDWARE_SCALE_ACTIVE_ALPHA = 0.80f;

constexpr char PREFERENCES_KEY[] = "controller";

// Per-warning severity: hidden, shown as a warning, or shown as an error that needs confirmation before brewing.
enum WarningLevel { WARNING_LEVEL_IGNORE = 0, WARNING_LEVEL_WARN = 1, WARNING_LEVEL_ERROR = 2 };
enum StatusDisplayMode { STATUS_DISPLAY_PROGRESS = 0, STATUS_DISPLAY_CHART = 1 };

struct AutoWakeupSchedule {
    String time;    // HH:MM format
    bool days[7]{}; // [Mon, Tue, Wed, Thu, Fri, Sat, Sun]
    String offTime; // HH:MM format, empty when the machine stays on

    AutoWakeupSchedule() : time("07:00") {
        // Default to all days enabled
        for (int i = 0; i < 7; i++) {
            days[i] = true;
        }
    }

    explicit AutoWakeupSchedule(const String &timeStr) : time(timeStr) {
        // Default to all days enabled
        for (int i = 0; i < 7; i++) {
            days[i] = true;
        }
    }

    AutoWakeupSchedule(const AutoWakeupSchedule &) = default;
    AutoWakeupSchedule(AutoWakeupSchedule &&) noexcept = default;
    AutoWakeupSchedule &operator=(const AutoWakeupSchedule &) = default;
    AutoWakeupSchedule &operator=(AutoWakeupSchedule &&) noexcept = default;
    ~AutoWakeupSchedule() = default;

    [[nodiscard]] bool isDayEnabled(const int dayOfWeek) const {
        // dayOfWeek: 1=Monday, 2=Tuesday, ..., 7=Sunday
        if (dayOfWeek < 1 || dayOfWeek > 7)
            return false;
        return days[dayOfWeek - 1];
    }

    void setDayEnabled(const int dayOfWeek, const bool enabled) {
        // dayOfWeek: 1=Monday, 2=Tuesday, ..., 7=Sunday
        if (dayOfWeek >= 1 && dayOfWeek <= 7) {
            days[dayOfWeek - 1] = enabled;
        }
    }

    bool operator==(const AutoWakeupSchedule &other) const {
        if (time != other.time || offTime != other.offTime)
            return false;
        for (int i = 0; i < 7; i++) {
            if (days[i] != other.days[i])
                return false;
        }
        return true;
    }
};

// Serialized as "time1|days1;time2|days2|off2" where days is a 7-bit string (e.g. "1111100" for weekdays) and off is optional
std::vector<AutoWakeupSchedule> parseAutoWakeupSchedules(const String &serialized);
String serializeAutoWakeupSchedules(const std::vector<AutoWakeupSchedule> &schedules);

template <> struct PreferencesCodec<std::vector<AutoWakeupSchedule>> {
    static std::vector<AutoWakeupSchedule> read(Preferences &prefs, const char *key, const std::vector<AutoWakeupSchedule> &def);
    static void write(Preferences &prefs, const char *key, const std::vector<AutoWakeupSchedule> &value);
};

// Persist only a compact profile reference, retaining legacy JSON reads.
struct MachineProfileSelectionCodec {
    static String read(Preferences &prefs, const char *key, const String &def);
    static void write(Preferences &prefs, const char *key, const String &value);
    static std::atomic<esp_err_t> lastError;
};

class Settings;
using SettingsCallback = std::function<void(Settings *)>;

class Settings {
  public:
    Settings();

    void batchUpdate(const SettingsCallback &callback);
    bool save(bool noDelay = false);
    String getSaveError() const;

    // Controller hardware settings (applied at controller startup).
    gm::MachineHardwareSettings getMachineHardware() const;
    float getNtcBrewNominalResistance() const { return ntcBrewNominalResistance.get(); }
    float getNtcBrewSeriesResistance() const { return ntcBrewSeriesResistance.get(); }
    float getNtcBrewSupplyVoltage() const { return ntcBrewSupplyVoltage.get(); }
    float getNtcBrewBeta() const { return ntcBrewBeta.get(); }
    float getNtcSteamNominalResistance() const { return ntcSteamNominalResistance.get(); }
    float getNtcSteamSeriesResistance() const { return ntcSteamSeriesResistance.get(); }
    float getNtcSteamSupplyVoltage() const { return ntcSteamSupplyVoltage.get(); }
    float getNtcSteamBeta() const { return ntcSteamBeta.get(); }
    bool getTankLevelEnabled() const { return tankLevelEnabled.get(); }
    bool getSteamLevelEnabled() const { return steamLevelEnabled.get(); }
    int getSystemLedFunction() const { return systemLedFunction.get(); }
    int getBaristaLedFunction() const { return baristaLedFunction.get(); }
    int getSystemLedBrightness() const { return systemLedBrightness.get(); }
    int getSystemLedMinBrightness() const { return std::min(systemLedMinBrightness.get(), systemLedBrightness.get()); }
    int getSystemLedCycleTimeMs() const { return systemLedCycleTimeMs.get(); }
    void setSystemLedMinBrightness(int value) {
        if (value >= 0 && value <= 255)
            systemLedMinBrightness.set(std::min(value, systemLedBrightness.get()));
    }
    void setSystemLedCycleTimeMs(int value) {
        if (value >= MIN_LED_CYCLE_MS && value <= MAX_LED_CYCLE_MS)
            systemLedCycleTimeMs.set(value);
    }
    int getBaristaLedBrightness() const { return baristaLedBrightness.get(); }
    int getBaristaLedMinBrightness() const { return std::min(baristaLedMinBrightness.get(), baristaLedBrightness.get()); }
    int getBaristaLedCycleTimeMs() const { return baristaLedCycleTimeMs.get(); }
    void setBaristaLedMinBrightness(int value) {
        if (value >= 0 && value <= 255)
            baristaLedMinBrightness.set(std::min(value, baristaLedBrightness.get()));
    }
    void setBaristaLedCycleTimeMs(int value) {
        if (value >= MIN_LED_CYCLE_MS && value <= MAX_LED_CYCLE_MS)
            baristaLedCycleTimeMs.set(value);
    }
    void setSystemLedBrightness(int value) {
        if (value >= 0 && value <= 255) {
            systemLedBrightness.set(value);
            if (systemLedMinBrightness.get() > value)
                systemLedMinBrightness.set(value);
        }
    }
    void setBaristaLedBrightness(int value) {
        if (value >= 0 && value <= 255) {
            baristaLedBrightness.set(value);
            if (baristaLedMinBrightness.get() > value)
                baristaLedMinBrightness.set(value);
        }
    }
    int getSteamRefillMode() const { return steamRefillMode.get(); }
    int getSteamRefillPostClearSeconds() const { return steamRefillPostClearSeconds.get(); }
    int getSteamLevelDebounceChecks() const { return steamLevelDebounceChecks.get(); }
    void setNtcBrewNominalResistance(float value) {
        if (std::isfinite(value) && value >= 100 && value <= 1000000)
            ntcBrewNominalResistance.set(value);
    }
    void setNtcBrewSeriesResistance(float value) {
        if (std::isfinite(value) && value >= 100 && value <= 1000000)
            ntcBrewSeriesResistance.set(value);
    }
    void setNtcBrewSupplyVoltage(float value) {
        if (std::isfinite(value) && value >= 0.5 && value <= 5.5)
            ntcBrewSupplyVoltage.set(value);
    }
    void setNtcBrewBeta(float value) {
        if (std::isfinite(value) && value >= 1000 && value <= 10000)
            ntcBrewBeta.set(value);
    }
    void setNtcSteamNominalResistance(float value) {
        if (std::isfinite(value) && value >= 100 && value <= 1000000)
            ntcSteamNominalResistance.set(value);
    }
    void setNtcSteamSeriesResistance(float value) {
        if (std::isfinite(value) && value >= 100 && value <= 1000000)
            ntcSteamSeriesResistance.set(value);
    }
    void setNtcSteamSupplyVoltage(float value) {
        if (std::isfinite(value) && value >= 0.5 && value <= 5.5)
            ntcSteamSupplyVoltage.set(value);
    }
    void setNtcSteamBeta(float value) {
        if (std::isfinite(value) && value >= 1000 && value <= 10000)
            ntcSteamBeta.set(value);
    }
    void setTankLevelEnabled(bool value) { tankLevelEnabled.set(value); }
    void setSteamLevelEnabled(bool value) { steamLevelEnabled.set(value); }
    void setSystemLedFunction(int value) {
        if (value >= 0 && value <= 6)
            systemLedFunction.set(value);
    }
    void setBaristaLedFunction(int value) {
        if (value >= 0 && value <= 6)
            baristaLedFunction.set(value);
    }
    void setSteamRefillMode(int value) {
        if (value >= 0 && value <= 2)
            steamRefillMode.set(value);
    }
    void setSteamRefillPostClearSeconds(int value) {
        if (value >= 0 && value <= 120)
            steamRefillPostClearSeconds.set(value);
    }
    void setSteamLevelDebounceChecks(int value) {
        if (value >= 1 && value <= 100)
            steamLevelDebounceChecks.set(value);
    }

    // Getters and setters
    int getTargetSteamTemp() const { return targetSteamTemp.get(); }
    int getTargetWaterTemp() const { return targetWaterTemp.get(); }
    int getTemperatureOffset() const { return temperatureOffset.get(); }
    float getPressureOffset() const { return pressureOffset.get(); }
    bool isPressureOffsetFlowDerived() const { return pressureOffsetFlowDerived.get(); }
    float getValveCalP1() const { return valveCalP1.get(); }
    float getValveCalF1() const { return valveCalF1.get(); }
    float getValveCalP2() const { return valveCalP2.get(); }
    float getValveCalF2() const { return valveCalF2.get(); }
    float getValveCalPMax() const { return valveCalPMax.get(); }
    float getValveCalFMax() const { return valveCalFMax.get(); }
    float getPressureScaling() const { return pressureScaling.get(); }
    float getScaleFactor1() const { return scaleFactor1.get(); }
    float getScaleFactor2() const { return scaleFactor2.get(); }
    uint16_t getHardwareScaleSampleRateSps() const { return static_cast<uint16_t>(hardwareScaleSampleRateSps.get()); }
    float getHardwareScaleIdleAlpha() const { return hardwareScaleIdleAlpha.get(); }
    float getHardwareScaleActiveAlpha() const { return hardwareScaleActiveAlpha.get(); }
    String getPreferredScaleSource() const { return preferredScaleSource.get(); }
    double getTargetGrindVolume() const { return targetGrindVolume.get(); }
    int getTargetGrindDuration() const { return targetGrindDuration.get(); }
    int getStartupMode() const { return startupMode.get(); }
    int getStandbyTimeout() const { return standbyTimeout.get(); }
    double getBrewDelay() const { return brewDelay.get(); }
    double getGrindDelay() const { return grindDelay.get(); }
    bool isDelayAdjust() const { return delayAdjust.get(); }
    bool isHeaterCoordinationEnabled() const { return heaterCoordinationEnabled.get(); }
    int getHeaterHandoverMs() const { return heaterHandoverMs.get(); }
    String getMachineProfileSelection() const { return machineProfileSelection.get(); }
    bool setMachineProfileSelection(const String &v);
    String getPid() const { return pid.get(); }
    String getSteamPid() const { return steamPid.get(); }
    String getPumpModelCoeffs() const { return pumpModelCoeffs.get(); }
    String getPumpSlipCoeffs() const { return pumpSlipCoeffs.get(); }
    String getWifiSsid() const { return wifiSsid.get(); }
    String getWifiPassword() const { return wifiPassword.get(); }
    String getWifiApPassword() const { return wifiApPassword.get(); }
    String getMdnsName() const { return mdnsName.get(); }
    bool isHomekit() const { return homekit.get(); }
    bool isVolumetricTarget() const { return volumetricTarget.get(); }
    String getOTAChannel() const { return otaChannel.get(); }
    String getSavedScale() const { return savedScale.get(); }
    String getSavedScaleName() const { return savedScaleName.get(); }
    int getDefaultSteamMode() const { return defaultSteamMode.get(); }
    void setDefaultSteamMode(int value) {
        if (value >= 0 && value <= 2)
            defaultSteamMode.set(value);
    }
    bool getPersistentSteamState() const { return persistentSteamState.get(); }
    void setPersistentSteamState(bool enabled);

    bool isBoilerFillActive() const { return boilerFillActive.get(); }
    int getStartupFillTime() const { return startupFillTime.get(); }
    int getSteamFillTime() const { return steamFillTime.get(); }
    int getStartupFillTrigger() const { return startupFillTrigger.get(); }
    float getStartupFillPressure() const { return startupFillPressure.get(); }
    float getSteamFillPressure() const { return steamFillPressure.get(); }
    String getStartupFillProfile() const { return startupFillProfile.get(); }
    String getSteamFillProfile() const { return steamFillProfile.get(); }
    bool isDosingCupEnabled() const { return dosingCupEnabled.get(); }
    bool isPortafilterEnabled() const { return portafilterEnabled.get(); }
    String getPortafilterScale() const { return portafilterScale.get(); }
    float getPortafilterWeight() const { return portafilterWeight.get(); }
    String getSmartDoseMode() const { return smartDoseMode.get(); }
    void setDosingCupEnabled(bool value) { dosingCupEnabled.set(value); }
    void setPortafilterEnabled(bool value) { portafilterEnabled.set(value); }
    void setPortafilterScale(const String &value) {
        if (value == "bluetooth" || value == "hardware")
            portafilterScale.set(value);
    }
    void setPortafilterWeight(float value) {
        if (value >= 0 && value <= 2000)
            portafilterWeight.set(value);
    }
    void setSmartDoseMode(const String &value) {
        if (value == "" || value == "cup" || value == "automatic" || value == "portafilter")
            smartDoseMode.set(value);
    }
    bool isSmartDoseActive() const { return smartDoseActive.get(); }
    bool isSmartDoseAutomagic() const { return smartDoseAutomagic.get(); }
    String getSmartDoseScale() const { return smartDoseScale.get(); }
    String getManualDoseScale() const { return manualDoseScale.get(); }
    void setManualDoseScale(const String &value) {
        if (value == "bluetooth" || value == "hardware")
            manualDoseScale.set(value);
    }
    float getDosingCupWeight() const { return dosingCupWeight.get(); }
    void setSmartDoseActive(bool value) { smartDoseActive.set(value); }
    void setSmartDoseAutomagic(bool value) { smartDoseAutomagic.set(value); }
    void setSmartDoseScale(const String &value) {
        if (value == "bluetooth" || value == "hardware")
            smartDoseScale.set(value);
    }
    void setDosingCupWeight(float value) {
        if (value >= 0.0f && value <= 2000.0f)
            dosingCupWeight.set(value);
    }
    bool isSmartGrindActive() const { return smartGrindActive.get(); }
    String getSetupStep() const { return setupStep.get(); }
    void setSetupStep(const String &value) { setupStep.set(value); }
    bool isSetupDone() const { return setupDone.get(); }
    bool isMahlkonigActive() const { return mahlkonigActive.get(); }
    String getMahlkonigRecipeProfiles() const { return mahlkonigRecipeProfiles.get(); }
    bool isMahlkonigRealStatus() const { return mahlkonigRealStatus.get(); }
    int getSmartGrindMode() const { return smartGrindMode.get(); }
    String getSmartGrindIp() const { return smartGrindIp.get(); }
    bool isHomeAssistant() const { return homeAssistant.get(); }
    String getHomeAssistantIP() const { return homeAssistantIP.get(); }
    String getHomeAssistantUser() const { return homeAssistantUser.get(); }
    String getHomeAssistantPassword() const { return homeAssistantPassword.get(); }
    int getHomeAssistantPort() const { return homeAssistantPort.get(); }
    String getHomeAssistantTopic() const { return homeAssistantTopic.get(); }
    bool isMomentaryButtons() const { return momentaryButtons.get(); }
    int getFlushDuration() const { return flushDuration.get(); } // seconds, 0 = as long as the button is held
    String getTimezone() const { return timezone.get(); }
    bool isClock24hFormat() const { return clock24hFormat.get(); }
    String getSelectedProfile() const { return selectedProfile.get(); }
    String getStartupProfile() const { return startupProfile.get(); }
    float getManualTemperature() const { return manualTemperature.get(); }
    float getManualWeight() const { return manualWeight.get(); }
    const std::vector<String> &getFavoritedProfiles() const { return favoritedProfiles.get(); }
    std::vector<String> getProfileOrder() const { return profileOrder.get(); }
    int getMainBrightness() const { return mainBrightness.get(); }
    int getStandbyBrightness() const { return standbyBrightness.get(); }
    int getStandbyBrightnessTimeout() const { return standbyBrightnessTimeout.get(); }
    int getWarnWaterLevel() const { return warnWaterLevel.get(); }
    int getWarnFlush() const { return warnFlush.get(); }
    int getWarnSteamSwitch() const { return warnSteamSwitch.get(); }
    int getWarnScaleConnected() const { return warnScaleConnected.get(); }
    int getWarnScaleBattery() const { return warnScaleBattery.get(); }
    int getWarnTemperature() const { return warnTemperature.get(); }
    int getWarnBackflush() const { return warnBackflush.get(); }
    int getWarnDescaling() const { return warnDescaling.get(); }
    int getBackflushIntervalDays() const { return backflushIntervalDays.get(); }   // 0 = off
    int getBackflushIntervalShots() const { return backflushIntervalShots.get(); } // 0 = off
    int getDescalingIntervalWeeks() const { return descalingIntervalWeeks.get(); } // 0 = off
    int getDescalingIntervalShots() const { return descalingIntervalShots.get(); } // 0 = off
    unsigned long getLastBackflushTime() const { return lastBackflushTime.get(); } // epoch seconds, 0 = never
    unsigned long getLastDescalingTime() const { return lastDescalingTime.get(); } // epoch seconds, 0 = never
    int getShotsSinceBackflush() const { return shotsSinceBackflush.get(); }
    int getShotsSinceDescaling() const { return shotsSinceDescaling.get(); }
    int getWifiApTimeout() const { return wifiApTimeout.get(); }
    float getSteamPumpPercentage() const { return steamPumpPercentage.get(); }
    float getSteamPumpCutoff() const { return steamPumpCutoff.get(); }
    int getThemeMode() const { return themeMode.get(); }
    int getStatusDisplayMode() const { return statusDisplayMode.get(); } // STATUS_DISPLAY_*
    int getHistoryIndex() const { return historyIndex.get(); }

    [[deprecated]]
    int getSunriseR() const {
        return sunriseR;
    }
    [[deprecated]]
    int getSunriseG() const {
        return sunriseG;
    }
    [[deprecated]]
    int getSunriseB() const {
        return sunriseB;
    }
    [[deprecated]]
    int getSunriseW() const {
        return sunriseW;
    }
    String getSunriseIdle() const { return sunriseIdle.get(); }
    String getSunriseActive() const { return sunriseActive.get(); }
    String getSunriseFinished() const { return sunriseFinished.get(); }
    String getSunriseError() const { return sunriseError.get(); }
    int getSunriseExtBrightness() const { return sunriseExtBrightness.get(); }
    bool getAlbaRefillInterlock() const { return albaRefillInterlock.get(); }
    int getEmptyTankDistance() const { return emptyTankDistance.get(); }
    int getFullTankDistance() const { return fullTankDistance.get(); }
    int getAltRelayFunction() const { return altRelayFunction.get(); }
    bool isAutoWakeupEnabled() const { return autowakeupEnabled.get(); }
    std::vector<AutoWakeupSchedule> getAutoWakeupSchedules() const { return autowakeupSchedules.get(); }
    String getButtonBehavior(int index) const {
        if (index >= 0 && index < buttonBehavior.get().size())
            return buttonBehavior.get()[index];
        return "";
    };
    std::vector<String> getButtonBehaviorList() const { return buttonBehavior.get(); }
    float getCommutationGain() const { return commutationGain.get(); }
    float getConvergenceGain() const { return convergenceGain.get(); }
    float getIntegralGain() const { return integralGain.get(); }
    float getMaxPumpPower() const { return maxPumpPower.get(); }
    float getMinPumpPower() const { return minPumpPower.get(); }

    void setTargetSteamTemp(int target_steam_temp);
    void setTargetWaterTemp(int target_water_temp);
    void setTemperatureOffset(int temperature_offset);
    void setPressureOffset(float pressure_offset);
    void setPressureOffsetFlowDerived(bool flow_derived);
    void setValveCalP1(float p1);
    void setValveCalF1(float f1);
    void setValveCalP2(float p2);
    void setValveCalF2(float f2);
    void setValveCalPMax(float pMax);
    void setValveCalFMax(float fMax);
    void setPressureScaling(float pressure_scaling);
    void setScaleFactors(float scale_factor_1, float scale_factor_2);
    void setHardwareScaleConfiguration(uint16_t sample_rate_sps, float idle_alpha, float active_alpha);
    void setPreferredScaleSource(const String &scaleSource);
    void setTargetGrindVolume(double target_grind_volume);
    void setTargetGrindDuration(int target_duration);
    void setStartupMode(int startup_mode);
    void setStandbyTimeout(int standby_timeout);
    void setBrewDelay(double brewDelay);
    void setGrindDelay(double grindDelay);
    void setDelayAdjust(bool delay_adjust);
    void setPid(const String &pid);
    void setSteamPid(const String &pid);
    void setHeaterCoordinationEnabled(bool enabled);
    void setHeaterHandoverMs(int handoverMs);
    void setPumpModelCoeffs(const String &pumpModelCoeffs);
    void setPumpSlipCoeffs(const String &pumpSlipCoeffs);
    void setWifiSsid(const String &wifiSsid);
    void setWifiPassword(const String &wifiPassword);
    void setWifiApPassword(const String &wifiApPassword);
    void setMdnsName(const String &mdnsName);
    void setHomekit(bool homekit);
    void setVolumetricTarget(bool volumetric_target);
    void setOTAChannel(const String &otaChannel);
    void setSavedScale(const String &savedScale);
    void setSavedScaleName(const String &savedScaleName);
    void setBoilerFillActive(bool boiler_fill_active);
    void setStartupFillTime(int startup_fill_time);
    void setSteamFillTime(int steam_fill_time);
    void setStartupFillTrigger(int startup_fill_trigger);
    void setStartupFillPressure(float startup_fill_pressure);
    void setSteamFillPressure(float steam_fill_pressure);
    void setStartupFillProfile(const String &startup_fill_profile);
    void setSteamFillProfile(const String &steam_fill_profile);
    void setSmartGrindActive(bool smart_grind_active);
    void setSetupDone(bool setup_done);
    void setMahlkonigActive(bool mahlkonig_active);
    void setMahlkonigRecipeProfiles(String profiles);
    void setMahlkonigRealStatus(bool mahlkonig_real_status);
    void setSmartGrindIp(String smart_grind_ip);
    void setSmartGrindMode(int smart_grind_mode);
    void setHomeAssistant(bool homeAssistant);
    void setHomeAssistantUser(const String &homeAssistantUser);
    void setHomeAssistantPassword(const String &homeAssistantPassword);
    void setHomeAssistantIP(const String &homeAssistantIP);
    void setHomeAssistantPort(int homeAssistantPort);
    void setHomeAssistantTopic(const String &homeAssistantTopic);
    void setMomentaryButtons(bool momentary_buttons);
    void setFlushDuration(int seconds);
    void setWarnWaterLevel(int level);
    void setWarnFlush(int level);
    void setWarnSteamSwitch(int level);
    void setWarnScaleConnected(int level);
    void setWarnScaleBattery(int level);
    void setWarnTemperature(int level);
    void setWarnBackflush(int level);
    void setWarnDescaling(int level);
    void setBackflushIntervalDays(int days);
    void setBackflushIntervalShots(int shots);
    void setDescalingIntervalWeeks(int weeks);
    void setDescalingIntervalShots(int shots);
    void setLastBackflushTime(unsigned long time);
    void setLastDescalingTime(unsigned long time);
    void setShotsSinceBackflush(int shots);
    void setShotsSinceDescaling(int shots);
    void setTimezone(String timezone);
    void setClockFormat(bool format_24h);
    void setSelectedProfile(String selected_profile);
    void setManualTemperature(float temperature);
    void setManualWeight(float weight);
    void setStartupProfile(String startup_profile);
    void setFavoritedProfiles(const std::vector<String> &favorited_profiles);
    void addFavoritedProfile(String profile);
    void removeFavoritedProfile(String profile);
    void setProfileOrder(std::vector<String> profile_order);
    void setMainBrightness(int main_brightness);
    void setStandbyBrightness(int standby_brightness);
    void setStandbyBrightnessTimeout(int standby_brightness_timeout);
    void setWifiApTimeout(int timeout);
    void setSteamPumpPercentage(float steam_pump_percentage);
    void setSteamPumpCutoff(float steam_pump_cutoff);
    void setThemeMode(int theme_mode);
    void setStatusDisplayMode(int status_display_mode);
    void setHistoryIndex(int history_index);
    [[deprecated]]
    void setSunriseR(int sunrise_r);
    [[deprecated]]
    void setSunriseG(int sunrise_g);
    [[deprecated]]
    void setSunriseB(int sunrise_b);
    [[deprecated]]
    void setSunriseW(int sunrise_w);
    void setSunriseIdle(String hexColor);
    void setSunriseActive(String hexColor);
    void setSunriseFinished(String hexColor);
    void setSunriseError(String hexColor);
    void setSunriseExtBrightness(int sunrise_ext_brightness);
    void setAlbaRefillInterlock(bool enabled) { albaRefillInterlock.set(enabled); }
    void setEmptyTankDistance(int empty_tank_distance);
    void setFullTankDistance(int full_tank_distance);
    void setAltRelayFunction(int alt_relay_function);
    void setAutoWakeupEnabled(bool enabled);
    void setAutoWakeupSchedules(const std::vector<AutoWakeupSchedule> &schedules);
    void setButtonBehavior(int index, String behavior);
    void setButtonBehaviorList(const std::vector<String> &behavior_list);

    void setCommutationGain(float commutationGain);
    void setConvergenceGain(float convergenceGain);
    void setIntegralGain(float integralGain);
    void setMaxPumpPower(float maxPumpPower);
    void setMinPumpPower(float minPumpPower);

  private:
    std::mutex saveMutex;
    Preferences preferences;
    PropertyRegistry registry; // must precede the properties, they register themselves here

    Property<float> ntcBrewNominalResistance{registry, "nbr0", 50000.0f};
    Property<float> ntcBrewSeriesResistance{registry, "nbrs", 10000.0f};
    Property<float> ntcBrewSupplyVoltage{registry, "nbvs", 4.096f};
    Property<float> ntcBrewBeta{registry, "nbbt", 3988.0f};
    Property<float> ntcSteamNominalResistance{registry, "nsr0", 50000.0f};
    Property<float> ntcSteamSeriesResistance{registry, "nsrs", 10000.0f};
    Property<float> ntcSteamSupplyVoltage{registry, "nsvs", 4.096f};
    Property<float> ntcSteamBeta{registry, "nsbt", 3988.0f};
    Property<bool> tankLevelEnabled{registry, "tl_en", false};
    Property<bool> steamLevelEnabled{registry, "sl_en", true};
    Property<int> systemLedFunction{registry, "led_sys_mode", 1};
    Property<int> baristaLedFunction{registry, "led_bar_mode", 3};
    Property<int> systemLedBrightness{registry, "led_sys_bri", 255};
    Property<int> systemLedMinBrightness{registry, "led_sys_min", 0};
    Property<int> systemLedCycleTimeMs{registry, "led_sys_ms", DEFAULT_LED_CYCLE_MS};
    Property<int> baristaLedBrightness{registry, "led_bar_bri", 255};
    Property<int> baristaLedMinBrightness{registry, "led_bar_min", 0};
    Property<int> baristaLedCycleTimeMs{registry, "led_bar_ms", DEFAULT_LED_CYCLE_MS};
    Property<int> steamRefillMode{registry, "rf_mode", 1};
    Property<int> steamRefillPostClearSeconds{registry, "rf_post", 0};
    Property<int> steamLevelDebounceChecks{registry, "sl_db", 25};

    Property<String> selectedProfile{registry, "sp", ""};
    Property<String> startupProfile{registry, "sup", ""}; // Empty = last used profile, otherwise profile ID
    Property<float> manualTemperature{registry, "mp_t", 93.0f};
    Property<float> manualWeight{registry, "mp_w", 36.0f};
    Property<int> targetSteamTemp{registry, "ts", 145};
    Property<int> targetWaterTemp{registry, "tw", 80};
    Property<int> temperatureOffset{registry, "to", DEFAULT_TEMPERATURE_OFFSET};
    Property<float> pressureOffset{registry, "poff", DEFAULT_PRESSURE_OFFSET};
    Property<bool> pressureOffsetFlowDerived{registry, "pofffd", DEFAULT_PRESSURE_OFFSET_FLOW_DERIVED};
    Property<float> valveCalP1{registry, "vcp1", DEFAULT_VALVE_CAL_P1};
    Property<float> valveCalF1{registry, "vcf1", DEFAULT_VALVE_CAL_F1};
    Property<float> valveCalP2{registry, "vcp2", DEFAULT_VALVE_CAL_P2};
    Property<float> valveCalF2{registry, "vcf2", DEFAULT_VALVE_CAL_F2};
    Property<float> valveCalPMax{registry, "vcpm", DEFAULT_VALVE_CAL_PMAX};
    // Read by the settings page only; the offset calculation uses the pressure above.
    Property<float> valveCalFMax{registry, "vcfm", DEFAULT_VALVE_CAL_FMAX};
    Property<float> pressureScaling{registry, "ps", DEFAULT_PRESSURE_SCALING};
    Property<float> scaleFactor1{registry, "sf1", 0.0f};
    Property<float> scaleFactor2{registry, "sf2", 0.0f};
    Property<int> hardwareScaleSampleRateSps{registry, "hs_rate", DEFAULT_HARDWARE_SCALE_SAMPLE_RATE_SPS};
    Property<float> hardwareScaleIdleAlpha{registry, "hs_ia", DEFAULT_HARDWARE_SCALE_IDLE_ALPHA};
    Property<float> hardwareScaleActiveAlpha{registry, "hs_aa", DEFAULT_HARDWARE_SCALE_ACTIVE_ALPHA};
    Property<String> preferredScaleSource{registry, "pss", "auto"};
    Property<double> targetGrindVolume{registry, "tgv", 18.0};
    Property<int> targetGrindDuration{registry, "tgd", 25000};
    Property<double> brewDelay{registry, "del_br", 800.0};
    Property<double> grindDelay{registry, "del_gd", 1000.0};
    Property<bool> delayAdjust{registry, "del_ad", true};
    Property<int> startupMode{registry, "sm", MODE_STANDBY};
    Property<bool> autowakeupEnabled{registry, "ab_en", false};
    Property<std::vector<AutoWakeupSchedule>> autowakeupSchedules{registry, "ab_schedules", {AutoWakeupSchedule("07:00")}};
    Property<int> standbyTimeout{registry, "sbt", DEFAULT_STANDBY_TIMEOUT_MS};
    Property<String> pid{registry, "pid", DEFAULT_PID};
    Property<String> steamPid{registry, "steamPid", ""};
    Property<String> wifiSsid{registry, "ws", ""};
    Property<String> wifiPassword{registry, "wp", ""};
    Property<String> wifiApPassword{registry, "wap", ""}; // empty until generated on first start
    Property<String> mdnsName{registry, "mn", DEFAULT_MDNS_NAME};
    Property<String> savedScale{registry, "ssc", ""};
    Property<String> savedScaleName{registry, "sscn", ""}; // advertised BLE name, shown while the scale is out of range
    Property<bool> homekit{registry, "hk", false};
    Property<bool> setupDone{registry, "setup_ok", false}; // first-run wizard finished
    Property<bool> volumetricTarget{registry, "vt", false};
    Property<bool> boilerFillActive{registry, "bf_a", false};
    Property<int> startupFillTime{registry, "bf_su", 5000};
    Property<int> steamFillTime{registry, "bf_st", 5000};
    Property<int> startupFillTrigger{registry, "bf_str", FILL_ON_BOOT};
    Property<float> startupFillPressure{registry, "bf_sup", 0.0f}; // bar, 0 = no limit
    Property<float> steamFillPressure{registry, "bf_stp", 0.0f};
    Property<String> startupFillProfile{registry, "bf_supr", ""}; // Empty = simple refill, otherwise profile ID
    Property<String> steamFillProfile{registry, "bf_stpr", ""};
    Property<bool> dosingCupEnabled{registry, "sd_cup_on", true};
    Property<bool> portafilterEnabled{registry, "sd_pf_on", true};
    Property<String> portafilterScale{registry, "sd_pf_scale", "bluetooth"};
    Property<float> portafilterWeight{registry, "sd_pf", 0.0f};
    // Empty means system default; an explicit preference survives temporary ineligibility.
    Property<String> smartDoseMode{registry, "sd_mode", ""};
    Property<bool> smartDoseActive{registry, "sd_a", false};
    Property<bool> smartDoseAutomagic{registry, "sd_auto", false};
    Property<String> smartDoseScale{registry, "sd_scale", "bluetooth"};
    Property<String> manualDoseScale{registry, "sd_manual", "bluetooth"};
    Property<float> dosingCupWeight{registry, "sd_cup", 0.0f};
    Property<bool> smartGrindActive{registry, "sg_a", false};
    Property<bool> smartGrindToggle{registry, "sg_t", false}; // legacy, seeds the smartGrindMode default
    Property<int> smartGrindMode{registry, "sg_m", 0};
    Property<String> smartGrindIp{registry, "sg_i", ""};
    Property<bool> mahlkonigActive{registry, "mk_a", false};
    Property<String> mahlkonigRecipeProfiles{registry, "mk_rp", ""}; // profile id per grinder recipe slot, "r1,r2,..."
    Property<bool> mahlkonigRealStatus{registry, "mk_rs", true}; // whether to return the actual machine status or always ready
    Property<bool> homeAssistant{registry, "ha_a", false};
    Property<String> homeAssistantUser{registry, "ha_u", ""};
    Property<String> homeAssistantPassword{registry, "ha_pw", ""};
    Property<String> homeAssistantIP{registry, "ha_i", ""};
    Property<int> homeAssistantPort{registry, "ha_p", 1883};
    Property<String> homeAssistantTopic{registry, "ha_t", DEFAULT_HOME_ASSISTANT_TOPIC};
    Property<bool> momentaryButtons{registry, "mb", false};
    Property<int> flushDuration{registry, "fl_dur", DEFAULT_FLUSH_DURATION_S};
    Property<String> timezone{registry, "tz", DEFAULT_TIMEZONE};
    Property<bool> clock24hFormat{registry, "clk_24h", true};
    Property<String> otaChannel{registry, "oc", DEFAULT_OTA_CHANNEL};
    Property<std::vector<String>> favoritedProfiles{registry, "fp", {}};
    Property<std::vector<String>> profileOrder{registry, "po", {}}; // persisted profile ordering
    Property<int> defaultSteamMode{registry, "steam_mode", 1};      // 0 = Off, 1 = On, 2 = Last
    Property<bool> persistentSteamState{registry, "sst", false};
    Property<float> steamPumpPercentage{registry, "spp", DEFAULT_STEAM_PUMP_PERCENTAGE};
    Property<float> steamPumpCutoff{registry, "spc", DEFAULT_STEAM_PUMP_CUTOFF};
    Property<int> historyIndex{registry, "hi", 0};

    Property<bool> heaterCoordinationEnabled{registry, "hco", true};
    Property<int> heaterHandoverMs{registry, "hcg", DEFAULT_HEATER_HANDOVER_MS};

    Property<String> setupStep{registry, "setup_step", "machine"};
    Property<String, MachineProfileSelectionCodec> machineProfileSelection{registry, "mc_profile", ""};

    // Display settings
    Property<int> mainBrightness{registry, "main_b", 16};
    Property<int> standbyBrightness{registry, "standby_b", 8};
    Property<int> standbyBrightnessTimeout{registry, "standby_bt", 60000}; // 60 seconds default
    Property<int> wifiApTimeout{registry, "wifi_apt", DEFAULT_WIFI_AP_TIMEOUT_MS};
    Property<int> themeMode{registry, "theme", 0};
    Property<int> statusDisplayMode{registry, "sdm", STATUS_DISPLAY_PROGRESS};

    // Warning levels (WarningLevel)
    Property<int> warnWaterLevel{registry, "wl_water", WARNING_LEVEL_WARN};
    Property<int> warnFlush{registry, "wl_flush", WARNING_LEVEL_WARN};
    Property<int> warnSteamSwitch{registry, "wl_switch", WARNING_LEVEL_WARN};
    Property<int> warnScaleConnected{registry, "wl_scale", WARNING_LEVEL_WARN};
    Property<int> warnScaleBattery{registry, "wl_scale_bat", WARNING_LEVEL_ERROR};
    Property<int> warnTemperature{registry, "wl_temp", WARNING_LEVEL_WARN};
    Property<int> warnBackflush{registry, "wl_backflush", WARNING_LEVEL_WARN};
    Property<int> warnDescaling{registry, "wl_descale", WARNING_LEVEL_WARN};

    // Cleaning schedule
    Property<int> backflushIntervalDays{registry, "cl_bid", 14};
    Property<int> backflushIntervalShots{registry, "cl_bis", 0};
    Property<int> descalingIntervalWeeks{registry, "cl_diw", 6};
    Property<int> descalingIntervalShots{registry, "cl_dis", 0};
    Property<unsigned long> lastBackflushTime{registry, "cl_lbt", 0};
    Property<unsigned long> lastDescalingTime{registry, "cl_ldt", 0};
    Property<int> shotsSinceBackflush{registry, "cl_sbf", 0};
    Property<int> shotsSinceDescaling{registry, "cl_sds", 0};

    // Sunrise settings (r/g/b/w are legacy load-only values that seed the idle color default)
    int sunriseR = 0;
    int sunriseG = 250;
    int sunriseB = 150;
    int sunriseW = 255;
    Property<String> sunriseIdle{registry, "sr_i", "#00FFFF"};
    Property<String> sunriseActive{registry, "sr_a", "#0000FF"};
    Property<String> sunriseFinished{registry, "sr_f", "#00FF00"};
    Property<String> sunriseError{registry, "sr_e", "#FF0000"};
    Property<int> sunriseExtBrightness{registry, "sr_exb", 75};
    Property<bool> albaRefillInterlock{registry, "alba_refill", false};
    Property<int> emptyTankDistance{registry, "sr_ed", 210};
    Property<int> fullTankDistance{registry, "sr_fd", 30};

    Property<int> altRelayFunction{registry, "alt_relay", ALT_RELAY_GRIND}; // Default to grind
    Property<std::vector<String>> buttonBehavior{registry, "btnb", {"brew", "steam", "water"}};

    // Pump settings
    Property<String> pumpModelCoeffs{registry, "pmc", DEFAULT_PUMP_MODEL_COEFFS};
    Property<String> pumpSlipCoeffs{registry, "psc", DEFAULT_PUMP_SLIP_COEFFS};
    Property<float> commutationGain{registry, "p_cm", DEFAULT_COMMUTATION_GAIN};
    Property<float> convergenceGain{registry, "p_cv", DEFAULT_CONVERGENCE_GAIN};
    Property<float> integralGain{registry, "p_ig", DEFAULT_INTEGRAL_GAIN};
    Property<float> maxPumpPower{registry, "p_mp", 1.0f};
    Property<float> minPumpPower{registry, "p_mnp", 0.0f}; // gear pump floor while it has a setpoint, 0..1

    bool doSave();
    xTaskHandle taskHandle;
    [[noreturn]] static void loopTask(void *arg);
};

#endif // SETTINGS_H
