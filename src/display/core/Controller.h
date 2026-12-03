#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "GaggiMateClient.h"
#include "PluginManager.h"
#include "Settings.h"
#include "SystemInfo.h"
#include <WiFi.h>
#include <atomic>
#include <cmath>
#include <display/core/ButtonHandler.h>
#include <display/core/GrindDose.h>
#include <display/core/ProfileManager.h>
#include <display/core/WarningManager.h>
#include <display/core/process/Process.h>
#include <display/drivers/Driver.h>
#include <memory>
#include <mutex>
#include <vector>
#ifndef GAGGIMATE_HEADLESS
#include <display/ui/default/DefaultUI.h>
#endif

const IPAddress WIFI_AP_IP(4, 4, 4, 1); // the IP address the web server, Samsung requires the IP to be in public space
const IPAddress WIFI_SUBNET_MASK(255, 255, 255, 0); // no need to change: https://avinetworks.com/glossary/subnet-mask/

enum class VolumetricMeasurementSource { INACTIVE, FLOW_ESTIMATION, BLUETOOTH, HARDWARE };

// What the display's standby label reports; shared with the web UI so headless users see the same thing.
enum SystemState {
    SYSTEM_STARTING,
    SYSTEM_WAITING_CONTROLLER,
    SYSTEM_READY,
    SYSTEM_UPDATING,
    SYSTEM_AUTOTUNING,
    SYSTEM_PROTOCOL_MISMATCH,
    SYSTEM_ERROR
};
const char *systemStateKey(SystemState state);

class Controller {
  public:
    Controller() = default;

    void setup();
    void connect();
    void loop();
    void loopLogic();
    void loopControl();

    void setMode(int newMode);
    void setTargetTemp(float temperature);
    void setPressureScale();
    void setScaleFactors();
    void setMachineHardware();
    bool isMachineHardwareReady() const {
        return !systemInfo.capabilities.dualBoiler ||
               (hardwareSessionReady && appliedHardwareHash == machineHardwareHash(settings.getMachineHardware()));
    }
    bool isMachineHardwareError() const { return hardwareConfigurationError; }
    void setPumpModelCoeffs();
    void setHeaterSettings();
    void setTargetGrindDuration(int duration);
    void setTargetGrindVolume(double volume);

    int getMode() const;

    float getTargetTemp() const;
    float getTargetSteamTemp() const;
    int getTargetGrindDuration() const;
    virtual float getCurrentTemp() const { return currentTemp; }
    virtual float getCurrentSteamTemp() const { return currentSteamTemp; }
    bool isActive() const;
    bool isGrindActive() const;
    bool isBrewActive() const;
    bool isUpdating() const;
    bool isAutotuning() const;
    bool isReady() const;
    bool isVolumetricAvailable() const;
    // Grind paths only (never brew): a connected grinder that grinds to a weight on its own scale, and whether the grind
    // screen / web grind card may offer the weight mode at all (grinder or scale).
    bool isGrindByWeightAvailable() const;
    bool isGrindWeightAvailable() const;
    bool isGrindRelayAvailable() const;
    // The grind's weight mode: the user's choice, forced on when only a grinder that weighs on its own can grind.
    bool isGrindWeightMode() const;
    // Weight range the grind target may take; the grinder's dose range when it grinds by weight, else the brew range.
    void getGrindTargetRange(double &minGrams, double &maxGrams) const;
    // Short text for a refused grind-by-weight start or a fault, empty once its GRIND_NOTICE_MS are over. Safe from any task.
    std::string getGrindNotice() const;
    bool isSDCard() const { return sdcard; }
    virtual float getTargetPressure() const { return targetPressure; }
    virtual float getTargetFlow() const { return targetFlow; }
    virtual float getCurrentPressure() const { return pressure; }
    virtual float getCurrentPuckFlow() const { return currentPuckFlow; }
    virtual float getCurrentPumpFlow() const { return currentPumpFlow; }
    virtual float getCurrentPumpPower() const { return currentPumpPower; }
    virtual float getCurrentHeaterPower() const { return currentHeaterPower; }
    virtual float getCurrentPuckResistance() const { return currentPuckResistance; }
    virtual float getCurrentCoffeeVolume() const { return currentCoffeeVolume; }
    virtual float getCurrentWaterPumped() const { return currentWaterPumped; }

    bool isTaskHealthy() const { return is_task_healthy(eTaskGetState(logicTaskHandle)); }

    void autotune(int testTime, int samples, int heaterWattage);
    void startProcess(Process *process);
    // Dereferencing the returned pointers requires holding getProcessLock() — the
    // logic task and control entry points delete them at any time (GM-147).
    Process *getProcess() const { return currentProcess.get(); }
    Process *getLastProcess() const { return lastProcess.get(); }
    std::recursive_mutex &getProcessLock() const { return processMutex; }
    // The grind dose the next shot may use (chg007): lock-free, any task. Peek at the start of a shot, consume it once the
    // shot is kept, only while the generation still matches.
    PendingGrindDose::Peek peekPendingGrindDose() const { return pendingGrindDose.peek(); }
    bool consumePendingGrindDose(PendingGrindDose::Generation generation) { return pendingGrindDose.consumeIfGeneration(generation); }
    Settings &getSettings() { return settings; }
    ProfileManager *getProfileManager() { return profileManager; }
#ifndef GAGGIMATE_HEADLESS
    DefaultUI *getUI() const { return ui; }
    bool areGaugeSetpointsInside() const { return gaugeSetpointsInside; }
#endif
    bool isErrorState() const { return error > 0; }
    int getError() const { return error; }
    SystemState getSystemState() const;
    String getSystemStateMessage() const;

    // Event callback methods
    void updateLastAction();
    void raiseTemp();
    void lowerTemp();
    void toggleSteamHeater();
    void setBrewHeaterTestActive(bool active) { brewHeaterTestActive = active; }
    void toggleWaterValve();
    bool isWaterValveActive() const { return waterValveActive; }
    bool isSteamControlsAvailable() const { return systemInfo.capabilities.dualBoiler; }
    bool isSteamHeaterActive() const { return systemInfo.capabilities.dualBoiler ? steamHeaterActive : mode != MODE_STANDBY; }
    void raiseSteamTemp();
    void lowerSteamTemp();
    void raiseBrewTarget();
    void lowerBrewTarget();
    void raiseGrindTarget();
    void lowerGrindTarget();
    void activate(bool ignoreWarnings = false);
    void cancelBrewConfirm();
    void deactivate();
    void clear();
    void activateGrind();
    void deactivateGrind();
    void activateStandby();
    void deactivateStandby();
    void onOTAUpdate();
    void onScreenReady();
    void onTargetToggle();
    void onTargetChange(ProcessTarget target);
    void onProfileSave() const;
    void onProfileSaveAsNew();
    void onVolumetricMeasurement(double measurement, VolumetricMeasurementSource source);
    VolumetricMeasurementSource getActiveScaleSource() const;
    VolumetricMeasurementSource getEffectiveScaleSource() const;
    VolumetricMeasurementSource getGrindScaleSource() const;
    VolumetricMeasurementSource getPreferredScaleSource() const;
    bool isScaleSourceHealthy(VolumetricMeasurementSource source) const;
    String getActiveScaleSourceName() const;
    bool isBluetoothScaleHealthy() const;
    bool isHardwareScaleHealthy() const;
    float getHardwareScaleCell1Weight() const { return hardwareScaleCell1Weight.load(); }
    float getHardwareScaleCell2Weight() const { return hardwareScaleCell2Weight.load(); }
    bool isHardwareScaleCell1Valid() const { return hardwareScaleCell1Valid.load(); }
    bool isHardwareScaleCell2Valid() const { return hardwareScaleCell2Valid.load(); }
    void onFlush();
    void onFlushRelease(); // ends a hold-to-flush; no-op otherwise
    int getWaterLevel() const {
        if (tankLevelPresent)
            return tankLevelOK ? 100 : 0;
        float reversedLevel = static_cast<float>(settings.getEmptyTankDistance()) -
                              static_cast<float>(std::min(settings.getEmptyTankDistance(), tofDistance));
        float range = static_cast<float>(settings.getEmptyTankDistance() - settings.getFullTankDistance());
        return static_cast<int>(std::min(reversedLevel / range * 100.0f, 100.0f));
    };
    int getTofDistance() const { return tofDistance; }

    void onVolumetricDelete();
    bool isLowWaterLevel() const { return getWaterLevel() < 20; };
    bool isTankLevelOK() const {
        if (tankLevelPresent)
            return tankLevelOK;
        return !usesAlbaTankLevel() || (hasTankLevelReading() && !isLowWaterLevel());
    }
    bool isSteamRefillTankLevelOK() const {
        if (tankLevelPresent)
            return tankLevelOK;
        return !settings.getAlbaRefillInterlock() || isTankLevelOK();
    }
    bool hasTankLevel() const { return tankLevelPresent || usesAlbaTankLevel(); }
    bool hasTankLevelReading() const {
        if (tankLevelPresent)
            return tankLevelKnown.load();
        return usesAlbaTankLevel() && tofLevelKnown.load() &&
               uint32_t(millis() - lastTofReading.load()) < ALBA_TANK_READING_TIMEOUT_MS;
    }
    bool hasSteamLevel() const { return systemInfo.capabilities.dualBoiler && settings.getSteamLevelEnabled(); }
    bool hasSteamLevelReading() const { return steamLevelKnown.load(); }
    bool isSteamBoilerLow() const { return steamBoilerLow; }
    bool isSteamSwitchOn() const { return steamSwitchOn; }
    bool isFlushPending() const { return flushPending; }
    WarningManager &getWarnings() { return warnings; }
    const WarningManager &getWarnings() const { return warnings; }

    SystemInfo getSystemInfo() const { return systemInfo; }

    GaggiMateClient *getClientController() { return &comms; }

  private:
    // Initialization methods
    void setupPanel();
    void seedSDCard();
    void setupBluetooth();
    void onSystemInfo(const char *hardware, const char *version, uint32_t protocolVersion, bool dimming, bool pressure,
                      bool ledControl, bool tof, bool dualBoiler, std::vector<uint32_t> addons);
    // Connected to a controller too old to speak the framed protocol: drive the
    // same path as a protocol-version mismatch (OTA recovery only). infoJson is
    // the legacy INFO characteristic contents (hardware/version/capabilities).
    void onIncompatibleController(const String &infoJson);
    void setupWifi();

    // Functional methods
    void updateControl();
    // Switch the BLE connection interval based on whether a process is running.
    // force re-applies even if the desired state is unchanged (use on connect).
    void applyConnectionPriority(bool force = false);

    // Process lifecycle (GM-147): the *Locked helpers assume processMutex is held and
    // collect the event ids to fire; the public wrappers dispatch them after unlocking
    // so plugin handlers never run under the lock (avoids lock-order inversions).
    bool isActiveLocked() const { return currentProcess != nullptr && currentProcess->isActive(); }
    void startProcessLocked(std::unique_ptr<Process> process, std::vector<const char *> &events);
    void activateGrindByWeight();
    void publishGrindByWeightWeight();
    void publishGrindByWeightNotice();
    // Stores the text for GRIND_NOTICE_MS (empty is ignored); a new one replaces and re-arms the old.
    void showGrindNotice(const std::string &text);
    bool grindByWeightOwnsWeight() const;
    void deactivateLocked(std::vector<const char *> &events);
    void afterDeactivate();
    // Relax the BLE interval only once the stop command has been acknowledged (see afterDeactivate()).
    bool relaxPending = false;
    unsigned long relaxRequestedAt = 0;
    static const unsigned long RELAX_TIMEOUT_MS = 1000;
    void clearLocked(std::vector<const char *> &events);
    void captureGrindDoseLocked(bool final);
    void dispatchEvents(const std::vector<const char *> &events);

    // Event handlers
    void onTempRead(float temperature);
    void onPressureRead(float pressure);

    // Physical buttons (GM-200): raw edges -> ButtonHandler -> behavior handlers. `pressed`
    // false only reaches the handlers for latching switches; momentary presses toggle.
    ButtonHandler::Config buttonConfig() const;
    void onButtonEvent(uint8_t index, ButtonHandler::Event event);
    void runButtonBehavior(const String &behavior, bool pressed);
    void handleBrewButton(bool pressed);
    void handleSteamButton(bool pressed);
    void handleWaterButton(bool pressed);
    void handleFlushButton(bool pressed);
    void handleProfileButton(bool pressed, const String &id);
    void handleProfileUpdate();
    void applyProfileDoseToGrindTarget();

    // Private Attributes
    Driver *driver = nullptr;
#ifndef GAGGIMATE_HEADLESS
    DefaultUI *ui = nullptr;
    bool gaugeSetpointsInside = false;
#endif
    GaggiMateClient comms;
    ButtonHandler buttons;
    hw_timer_t *timer = nullptr;
    Settings settings;
    PluginManager *pluginManager{};
    ProfileManager *profileManager{};
    WarningManager warnings;

    int mode = MODE_BREW;
    float currentTemp = 0.0f;
    float currentSteamTemp = 0.0f;
    float pressure = 0.0f;
    float targetPressure = 0.0f;
    float currentPuckFlow = 0.0f;
    float currentPumpFlow = 0.0f;
    float currentPumpPower = 0.0f;
    float currentHeaterPower = 0.0f;
    float currentPuckResistance = 0.0f;
    float currentCoffeeVolume = 0.0f;
    float currentWaterPumped = 0.0f;
    float targetFlow = 0.0f;
    int tofDistance = 0;

    SystemInfo systemInfo{};

    // Last control values sent to the controller. updateControl() only
    // transmits components that differ from these (the controller is stateful
    // and delivery is acknowledged). Cleared on (re)connect, a dropped frame and link settle.
    BoilerCommand lastBoiler{};
    BoilerCommand lastBoiler2{};
    PumpCommand lastPump{};
    // Reused under processMutex; sendBatch copies the payloads into its queue.
    // Keep this large protobuf batch off the UI task's limited stack.
    gm::Payload controlBatch[8];
    RelayCommand lastRelay{};
    RelayCommand lastRefill{};
    RelayCommand lastWater{};
    bool lastAlt = false;
    std::atomic<bool> controlStateSent{false};
    std::atomic<bool> stateResendPending{false}; // set from comms threads, serviced in loop()
    unsigned long settleResendAt = 0;            // one full re-send once a fresh link has settled (0 = none)
    static const unsigned long STATE_SETTLE_RESEND_MS = 5000;
    void requestStateResend() { stateResendPending = true; }

    // BLE connection-interval priority: tight while a process runs, relaxed when
    // idle (frees radio airtime for Wi-Fi). Tracks the last requested state.
    bool connLowLatency = false;

    // Guards currentProcess/lastProcess lifecycle across tasks (UI, AsyncTCP, BLE
    // callbacks, logic task). Recursive: locked composites call locked primitives.
    mutable std::recursive_mutex processMutex;
    std::unique_ptr<Process> currentProcess;
    std::unique_ptr<Process> lastProcess;
    // Dose-in left by the last finished grind for the next shot's history note (chg007). Written under processMutex,
    // read lock-free by the history task. grindDoseDecided: lastProcess's grind has been decided (processMutex).
    PendingGrindDose pendingGrindDose;
    bool grindDoseDecided = false;

    unsigned long grindActiveUntil = 0;
    mutable std::mutex grindNoticeMutex; // guards the three fields below; never held across LVGL or WebSocket calls
    std::string grindNotice;
    unsigned long grindNoticeSince = 0; // millis() when it was shown; compared by difference, so the wrap is harmless
    std::atomic<float> lastGbwWeight{NAN}; // last grinder weight published; reset by UI/web tasks, compared in the loop task
    unsigned long lastPing = 0;
    unsigned long lastProgress = 0;
    unsigned long lastAction = 0;
    bool loaded = false;
    bool updating = false;
    bool autotuning = false;
    bool isApConnection = false;
    // WiFi up/down is signalled (flag only) from the Arduino WiFi event task and
    // acted on in loop(): doing server/socket/mDNS start-stop in that small-stack
    // callback corrupted the heap under load. See setupWifi() + loop().
    volatile bool wifiConnectedPending = false;
    volatile bool wifiDisconnectedPending = false;
    bool initialized = false;
    bool screenReady = false;
    bool waitingForController = false;
    unsigned long connectStartTime = 0;
    // Re-send the config burst for a few seconds after a (re)connect (see loop()).
    unsigned long configResendUntil = 0;
    unsigned long lastConfigResend = 0;
    static const unsigned long CONFIG_RESEND_WINDOW_MS = 8000;
    static const unsigned long CONFIG_RESEND_INTERVAL_MS = 1000;
    bool processCompleted = false;
    std::atomic<uint32_t> appliedHardwareHash{0};
    std::atomic<bool> hardwareSessionReady{false};
    std::atomic<bool> hardwareConfigurationError{false};
    std::atomic<bool> brewHeaterTestActive{false};
    bool steamHeaterActive = false;
    bool steamReady = false;
    bool steamSwitchOn = false;
    bool flushPending = false; // no flush since entering brew mode, waking up, or the last shot
    bool waterValveActive = false;
    bool waterButtonPressed = false;
    bool sdcard = false;
    void onSteamLevelRead(bool low);
    bool steamBoilerLow = false;
    bool usesAlbaTankLevel() const {
        return systemInfo.capabilities.dualBoiler && !settings.getTankLevelEnabled() && systemInfo.capabilities.tof;
    }
    // Alba reports a filtered distance every five seconds; tolerate two missed
    // reports before preventing refill on a stale reading.
    static constexpr uint32_t ALBA_TANK_READING_TIMEOUT_MS = 15000;
    std::atomic<bool> tofLevelKnown{false};
    std::atomic<uint32_t> lastTofReading{0};
    std::atomic<bool> tankLevelKnown{false};
    std::atomic<bool> steamLevelKnown{false};
    bool tankLevelPresent = false;
    bool tankLevelOK = true;
    unsigned long steamRefillClearedAt = 0;
    bool steamRefillPostClear = false;
    int error = 0;

    // Bluetooth scale connection monitoring
    VolumetricMeasurementSource currentVolumetricSource = VolumetricMeasurementSource::INACTIVE;
    std::atomic<unsigned long> lastBluetoothMeasurement{0};
    std::atomic<unsigned long> lastHardwareMeasurement{0};
#ifdef NIGHTLY_BUILD
    // The virtual scale runs in parallel with a physical scale. If the selected
    // physical source stops reporting, preserve continuity by applying the
    // estimator's change since the last good physical measurement.
    double latestFlowEstimation = 0.0;
    double estimatorAtLastPhysicalMeasurement = 0.0;
    double lastPhysicalMeasurement = 0.0;
    double flowEstimationOffset = 0.0;
    bool flowEstimationValid = false;
    bool physicalMeasurementValid = false;
    bool physicalEstimatorBaselineValid = false;
#endif
    std::atomic<float> hardwareScaleCell1Weight{0.0f};
    std::atomic<float> hardwareScaleCell2Weight{0.0f};
    std::atomic<bool> hardwareScaleCell1Valid{false};
    std::atomic<bool> hardwareScaleCell2Valid{false};
    static const unsigned long BLUETOOTH_GRACE_PERIOD_MS = 1500; // 1.5 second grace period
    static const unsigned long HARDWARE_GRACE_PERIOD_MS = 1500;
    static const unsigned long CONTROLLER_WAITING_TIMEOUT_MS = 10000;

    xTaskHandle logicTaskHandle;

    static void loopLogicTask(void *arg);
};

#endif // CONTROLLER_H
