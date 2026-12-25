#ifndef WEBUIPLUGIN_H
#define WEBUIPLUGIN_H

#define ELEGANTOTA_USE_ASYNC_WEBSERVER 1

#include <DNSServer.h>
#include <memory>
#include <vector>

#include "GitHubOTA.h"
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <display/core/Plugin.h>
#include <display/plugins/WebSocketHandler.h>
#include <display/util/PsramAllocator.h>
#ifndef GAGGIMATE_SIM
#include <esp_ota_ops.h>
#endif

constexpr size_t UPDATE_CHECK_INTERVAL = 30 * 60 * 1000;
constexpr size_t DNS_PERIOD = 50;

const String LOCAL_URL = "http://4.4.4.1/";
const String RELEASE_URL = "https://github.com/jniebuhr/gaggimate/releases/";
// Headless builds must pull their own release assets; the screen firmware would not boot on them.
#ifdef GAGGIMATE_HEADLESS
constexpr char OTA_DISPLAY_FIRMWARE[] = "display-headless-firmware.bin";
constexpr char OTA_DISPLAY_FILESYSTEM[] = "display-headless-filesystem.bin";
#else
constexpr char OTA_DISPLAY_FIRMWARE[] = "display-firmware.bin";
constexpr char OTA_DISPLAY_FILESYSTEM[] = "display-filesystem.bin";
#endif

class ProfileManager;
class MachineProfileStore;

class WebUIPlugin : public Plugin {
  public:
    WebUIPlugin();
    void setup(Controller *controller, PluginManager *pluginManager) override;
    void loop() override;

  private:
    void setupServer();
    void start();
    void stop();

    // OTA requests arrive over the WebSocket but are executed here, where GitHubOTA lives
    void handleOTASettings(JsonDocument &request);
    void handleOTAStart(JsonDocument &request);

    // HTTP handlers
    // Serves the web UI from the firmware-embedded, memory-mapped flash blob
    // (catch-all for any path not claimed by an explicit route). [GM-106]
    void serveWebAsset(AsyncWebServerRequest *request);
    void handleMachineProfiles(AsyncWebServerRequest *request);
    void handleSettings(AsyncWebServerRequest *request);
    void handleBLEScaleList(AsyncWebServerRequest *request);
    void handleBLEScaleScan(AsyncWebServerRequest *request);
    void handleBLEScaleConnect(AsyncWebServerRequest *request);
    void handleBLEScaleInfo(AsyncWebServerRequest *request);
    void handleBLEScaleForget(AsyncWebServerRequest *request);
    void updateOTAStatus(const String &version);
    void updateOTAProgress(uint8_t phase, int progress);

    // Core dump download
    void handleCoreDumpDownload(AsyncWebServerRequest *request);

    // Profile images on the SD card (pre-converted 300x300 RGB565 from the web UI)
    void handleProfileImage(AsyncWebServerRequest *request);
    void handleProfileImageBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);

    // Local wireless firmware upload (POST /api/ota/upload?cp=display|controller)
    void handleLocalOtaUpload(AsyncWebServerRequest *request);
    void handleLocalOtaUploadBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);
    void cleanupLocalOtaUpload(bool removeControllerStagingFile);
    void releaseLocalOtaReservation();
    void handleLocalOtaConfirm();
    void handleLocalOtaConfirmCancel();

    GitHubOTA *ota = nullptr;
    AsyncWebServer server;
    WebSocketHandler wsHandler;
    Controller *controller = nullptr;
    PluginManager *pluginManager = nullptr;
    std::unique_ptr<DNSServer> dnsServer;
    ProfileManager *profileManager = nullptr;
    MachineProfileStore *machineProfiles = nullptr;

    long lastUpdateCheck = 0;
    long lastDns = 0;
    bool updating = false;
    bool apMode = false;
    bool serverRunning = false;
    bool pluginHooksRegistered = false;
    String updateComponent = "";

    // One upload at a time; a new upload takes over a stale one whose client went away.
    AsyncWebServerRequest *imageUploadRequest = nullptr;
    File imageUploadFile;
    String imageUploadError;

    // Local OTA upload state (display partition stream or LittleFS staging for BLE controller flash)
    AsyncWebServerRequest *otaUploadRequest = nullptr;
    std::vector<AsyncWebServerRequest *> otaUploadRejectedRequests;
#ifndef GAGGIMATE_SIM
    esp_ota_handle_t otaUploadHandle = 0;
    const esp_partition_t *otaUploadPartition = nullptr;
#endif
    File otaUploadFile;
    String otaUploadError;
    int otaUploadStatus = 400;
    String otaUploadComponent;
    bool localControllerOtaPending = false;
    bool localOtaEnablePending = false;
    unsigned long localOtaEnablePendingAt = 0;
    bool localOtaUploadPendingConfirm = false;
    bool otaUploadReserved = false;
    bool otaUploadPromotedControllerFile = false;
    unsigned long pendingRestartAt = 0;
};

#endif // WEBUIPLUGIN_H
