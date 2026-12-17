#include "WifiApSelect.h"

#ifndef GAGGIMATE_SIM // uses the ESP-IDF Wi-Fi driver; the simulator has none

#include <WiFi.h>
#include <atomic>
#include <cstring>
#include <esp_log.h>
#include <esp_wifi.h>

static constexpr char LOG_TAG[] = "WifiApSelect";

namespace wifi_select {

namespace {
// Same timing as the setup wizard scan: short enough to keep the AP usable for a phone.
constexpr uint32_t SCAN_MIN_MS_PER_CHANNEL = 50;
constexpr uint32_t SCAN_MAX_MS_PER_CHANNEL = 120;
constexpr uint8_t SCAN_HOME_DWELL_MS = 30;

std::atomic<bool> scanDone{false};
bool handlerRegistered = false;
// The scan config points to the SSID. Keep a copy that lives while the scan runs.
uint8_t scanSsid[33] = {};

} // namespace

void init() {
    if (handlerRegistered)
        return;
    // Arduino collects the results in its own SCAN_DONE handling before it calls user handlers.
    WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) { scanDone = true; }, ARDUINO_EVENT_WIFI_SCAN_DONE);
    handlerRegistered = true;
}

bool startScan(const String &ssid) {
    init();
    WiFi.scanDelete();
    scanDone = false;

    std::memset(scanSsid, 0, sizeof(scanSsid));
    std::strncpy(reinterpret_cast<char *>(scanSsid), ssid.c_str(), sizeof(scanSsid) - 1);

    // Arduino's scanNetworks() leaves home_chan_dwell_time uninitialized, so set up the scan here.
    wifi_scan_config_t config = {};
    config.ssid = scanSsid;
    config.scan_type = WIFI_SCAN_TYPE_ACTIVE;
    config.scan_time.active.min = SCAN_MIN_MS_PER_CHANNEL;
    config.scan_time.active.max = SCAN_MAX_MS_PER_CHANNEL;
    config.home_chan_dwell_time = SCAN_HOME_DWELL_MS;
    const esp_err_t err = esp_wifi_scan_start(&config, false);
    if (err != ESP_OK) {
        ESP_LOGW(LOG_TAG, "Scan for '%s' did not start: %s", ssid.c_str(), esp_err_to_name(err));
        return false;
    }
    return true;
}

bool scanFinished() { return scanDone.load() && WiFi.scanComplete() != WIFI_SCAN_RUNNING; }

ApChoice takeStrongest(const String &ssid) {
    ApChoice choice;
    const int16_t count = WiFi.scanComplete();
    for (int16_t i = 0; i < count; i++) {
        if (WiFi.SSID(i) != ssid)
            continue;
        choice.matches++;
        const int32_t rssi = WiFi.RSSI(i);
        ESP_LOGI(LOG_TAG, "  AP %s ch=%d rssi=%d", formatBssid(WiFi.BSSID(i)).c_str(), WiFi.channel(i), rssi);
        if (!choice.found || rssi > choice.rssi) {
            choice.found = true;
            choice.rssi = rssi;
            choice.channel = WiFi.channel(i);
            std::memcpy(choice.bssid, WiFi.BSSID(i), sizeof(choice.bssid));
        }
    }
    WiFi.scanDelete();
    scanDone = false;
    if (choice.found) {
        ESP_LOGI(LOG_TAG, "Strongest AP for '%s': %s ch=%d rssi=%d (%d APs)", ssid.c_str(), formatBssid(choice.bssid).c_str(),
                 choice.channel, choice.rssi, choice.matches);
    } else {
        ESP_LOGW(LOG_TAG, "No AP found for '%s' (%d networks in scan)", ssid.c_str(), count < 0 ? 0 : count);
    }
    return choice;
}

ApChoice scanStrongest(const String &ssid, unsigned long timeoutMs) {
    if (!startScan(ssid))
        return {};
    const unsigned long start = millis();
    while (!scanFinished()) {
        if (millis() - start > timeoutMs) {
            ESP_LOGW(LOG_TAG, "Scan for '%s' timed out after %lums", ssid.c_str(), timeoutMs);
            esp_wifi_scan_stop();
            WiFi.scanDelete();
            scanDone = false;
            return {};
        }
        delay(50);
    }
    return takeStrongest(ssid);
}

String formatBssid(const uint8_t *bssid) {
    if (bssid == nullptr)
        return "--";
    char buf[18];
    snprintf(buf, sizeof(buf), "%02x:%02x:%02x:%02x:%02x:%02x", bssid[0], bssid[1], bssid[2], bssid[3], bssid[4], bssid[5]);
    return String(buf);
}

} // namespace wifi_select

#endif // GAGGIMATE_SIM
