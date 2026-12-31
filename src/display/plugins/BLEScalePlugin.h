#ifndef BLESCALEPLUGIN_H
#define BLESCALEPLUGIN_H
#include "../core/Plugin.h"
#include "remote_scales.h"
#include "remote_scales_plugin_registry.h"
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <memory>
#include <mutex>

void on_ble_measurement(float value);

constexpr unsigned long UPDATE_INTERVAL_MS = 1000;
// Listening window after a scan request before scale:scan:complete; the lib's scan itself is continuous.
constexpr unsigned long SCAN_WINDOW_MS = 5000;
// Restart period of the continuous scale scan; NimBLE keeps advertisers whose scan response never arrived until the scan ends.
constexpr unsigned long SCAN_REFRESH_MS = 60000;
// Drop deferred tare requests older than this so a stalled loop never tares mid-shot.
constexpr unsigned long TARE_REQUEST_MAX_AGE_MS = 500;
constexpr unsigned long TARE_WAIT_TIMEOUT_MS = 500;

class BLEScalePlugin : public Plugin {
  public:
    BLEScalePlugin();
    ~BLEScalePlugin();

    void setup(Controller *controller, PluginManager *pluginManager) override;
    void loop() override;

    void connect(const std::string &uuid);
    void scan();
    void forget();
    void disconnect();
    void onMeasurement(float value);
    bool isConnected() { return scale != nullptr && scale->isConnected(); };
    std::string getName() {
        if (scale != nullptr && scale->isConnected()) {
            return scale->getDeviceName();
        }
        return "";
    };
    std::string getUUID() {
        if (scale != nullptr && scale->isConnected()) {
            return scale->getDeviceAddress();
        }
        return "";
    };
    int getRSSI() {
        if (scale != nullptr && scale->isConnected()) {
            return scale->getRSSI();
        }
        return 0;
    };

    std::vector<DiscoveredDevice> getDiscoveredScales() const;
    void tare();

    // Accessors for the native scale fields that drivers optionally expose
    // (see RemoteScales). Each returns a sentinel value if not supported.
    float getFlowRate() const { return scale != nullptr && scale->hasFlowRate() ? scale->getFlowRate() : 0.0f; }
    bool hasFlowRate() const { return scale != nullptr && scale->hasFlowRate(); }
    uint8_t getBatteryLevel() const {
        return scale != nullptr && scale->hasBatteryLevel() ? scale->getBatteryLevel() : REMOTE_SCALES_BATTERY_UNKNOWN;
    }
    bool hasBatteryLevel() const { return scale != nullptr && scale->hasBatteryLevel(); }
    ScaleWeightUnit getWeightUnit() const {
        return scale != nullptr && scale->hasWeightUnit() ? scale->getWeightUnit() : ScaleWeightUnit::UNKNOWN;
    }
    bool hasWeightUnit() const { return scale != nullptr && scale->hasWeightUnit(); }
    uint32_t getScaleTimerMs() const { return scale != nullptr && scale->hasScaleTimer() ? scale->getScaleTimerMs() : 0; }
    bool hasScaleTimer() const { return scale != nullptr && scale->hasScaleTimer(); }

  private:
    void update();
    void processDeferredCommands();
    void performTare() const;
    void performStopTimer() const;
    void pollScaleMetadata();

    void maintainScan(unsigned long now);
    void establishConnection();
    void emitScanComplete();
    void emitConnectError(const std::string &address, const char *reason);

    struct ConnectRequest {
        std::atomic<bool> pending{false};
        std::mutex mutex;
        std::string uuid;
    };

    struct DeferredRequests {
        std::atomic<bool> scan{false};      // set by scan() from any task, consumed in loop()
        std::atomic<bool> forget{false};    // set by forget() from any task, consumed in loop()
        std::atomic<uint32_t> tareSeq{0};   // incremented by off-loop tare(), consumed in loop()
        std::atomic<uint32_t> tareDone{0};  // updated by loop() after handling or expiring a tare request
        std::atomic<unsigned long> tareAt{0};
        std::atomic<bool> stopTimer{false}; // set from off-loop brew:end, consumed in loop()
    };

    std::atomic<bool> active{false};
    std::atomic<bool> shutdownPending{false}; // set on entering standby, consumed by loop() before disconnecting
    std::atomic<TaskHandle_t> loopTaskHandle{nullptr};
    ConnectRequest connectReq;
    DeferredRequests deferred;
    bool scanWindowOpen = false;
    unsigned long scanDeadline = 0;
    unsigned long scanRunningSince = 0; // 0 = scanner not running

    unsigned long lastUpdate = 0;

    // Cached scale-metadata values used to avoid firing an event for each
    // unchanged poll tick. Reset when the scale disconnects.
    uint8_t lastBatteryLevel = REMOTE_SCALES_BATTERY_UNKNOWN;
    ScaleWeightUnit lastWeightUnit = ScaleWeightUnit::UNKNOWN;

    // Rate limiting for callbacks
    unsigned long lastMeasurementTime = 0;
    static constexpr unsigned long MIN_MEASUREMENT_INTERVAL_MS = 10; // Max 100 measurements per second

    Controller *controller = nullptr;
    PluginManager *pluginManager = nullptr;
    RemoteScalesPluginRegistry *pluginRegistry = nullptr;
    std::unique_ptr<RemoteScalesScanner> scanner;
    std::unique_ptr<RemoteScales> scale = nullptr;
};

extern BLEScalePlugin BLEScales;

#endif // BLESCALEPLUGIN_H
