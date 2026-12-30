#ifndef WEBSOCKETHANDLER_H
#define WEBSOCKETHANDLER_H

#include "WebSocketMessage.h"
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <atomic>
#include <display/util/PsramAllocator.h>
#include <display/util/PsramStlAllocator.h>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

constexpr size_t STATUS_PERIOD = 500;
constexpr size_t STATE_RESEND_PERIOD = 10000; // full slow-state resend even without changes
constexpr size_t CLEANUP_PERIOD = 1000;

class Controller;
class PluginManager;
class ProfileManager;

// Owns the /ws endpoint: request dispatch, status publishing, and forwarding plugin events to browsers.
class WebSocketHandler {
  public:
    using RequestHandler = std::function<void(JsonDocument &request)>;
    using ClientRequestHandler = std::function<void(uint32_t clientId, JsonDocument &request)>;
    using StatusProvider = std::function<void(JsonDocument &status)>;

    WebSocketHandler();
    void setup(Controller *controller, PluginManager *pluginManager);
    void attach(AsyncWebServer &server);
    void loop(unsigned long now);

    void cleanupClients() { ws.cleanupClients(); }
    void closeAll() { ws.closeAll(); }
    bool hasClients() { return ws.count() != 0; }
    void broadcastJson(JsonDocument &doc);
    void sendJson(uint32_t clientId, JsonDocument &doc);

    // Plugin hook: handles a request `tp` the built-in dispatch does not know; runs on the AsyncTCP task.
    void registerRequestHandler(const String &type, ClientRequestHandler handler) {
        pluginRequestHandlers[type] = std::move(handler);
    }

    // Plugin hook: adds fields to every evt:status telemetry frame; runs on the loop task.
    void registerStatusProvider(StatusProvider provider) { statusProviders.push_back(std::move(provider)); }

    // OTA is driven by WebUIPlugin; the two OTA requests are routed back to it.
    void onOtaSettings(RequestHandler handler) { otaSettingsHandler = std::move(handler); }
    void onOtaStart(RequestHandler handler) { otaStartHandler = std::move(handler); }
    void setUpdateAvailableProvider(std::function<bool()> provider) { updateAvailableProvider = std::move(provider); }

  private:
    void handleWebSocketData(uint32_t cid, const AwsFrameInfo &info, const uint8_t *data, size_t len);
    void dispatchRequest(uint32_t cid, JsonDocument &doc);
    void handleControlRequest(uint32_t cid, const String &msgType, JsonDocument &doc);
    void handleAutotuneStart(uint32_t clientId, JsonDocument &request);
    void handleProfileRequest(uint32_t clientId, JsonDocument &request);
    void handleFlushStart(uint32_t clientId, JsonDocument &request);
    void handleFlushStop(uint32_t clientId, JsonDocument &request);
    void broadcastBuffer(const AsyncWebSocketSharedBuffer &buffer);
    void publishState(unsigned long now);
    void publishTelemetry();
    void sendAutotuneResult();
    void sendAutotuneFailed();

    // Disconnect can run on the cleanup task, not just the AsyncTCP task.
    using PsramString = std::basic_string<char, std::char_traits<char>, PsramStlAllocator<char>>;
    std::mutex rxMutex;
    using Message = WebSocketMessage<PsramString>;
    std::unordered_map<uint32_t, Message> rxBuffers;
    AsyncWebSocketSharedBuffer lastStateBuffer; // Access via atomic_load/store across connect and loop.
    AsyncWebSocket ws;
    Controller *controller = nullptr;
    PluginManager *pluginManager = nullptr;
    ProfileManager *profileManager = nullptr;
    RequestHandler otaSettingsHandler;
    RequestHandler otaStartHandler;
    std::map<String, ClientRequestHandler> pluginRequestHandlers;
    std::vector<StatusProvider> statusProviders;
    std::function<bool()> updateAvailableProvider; // OTA state for the `up` status field

    long lastStatus = 0;
    long lastStateSent = 0;
    long lastCleanup = 0;
    unsigned long lastHardwareScaleDiagnostic = 0;

    std::atomic<float> currentBluetoothWeight{0.0f};
    std::atomic<float> currentActiveWeight{0.0f};
    // Reused for every 500ms status broadcast. Allocating a fresh JsonDocument
    // each tick was a major contributor to internal-heap fragmentation
    // (device reports 33%+ fragmentation, causing AsyncTCP buffer allocs to
    // stall mid-asset-serve). Keeping one doc lets its underlying pool grow
    // once and stay put.
    JsonDocument statusDoc{&psramAllocator};
    // Independent 5 Hz calibration stream, without increasing general status traffic.
    JsonDocument hardwareScaleDiagnosticDoc{&psramAllocator};
};

#endif // WEBSOCKETHANDLER_H
