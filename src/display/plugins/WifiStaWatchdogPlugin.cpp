#include "WifiStaWatchdogPlugin.h"
#include "../core/Controller.h"
#include "../core/Settings.h"
#include <WiFi.h>
#include <esp_log.h>
#include <esp_wifi.h>

static constexpr char LOG_TAG[] = "WifiStaWd";

void WifiStaWatchdogPlugin::setup(Controller *c, PluginManager *pluginManager) {
    controller = c;
    ssid = controller->getSettings().getWifiSsid();
    pass = controller->getSettings().getWifiPassword();
    armed = ssid.length() > 0 && pass.length() > 0;
    lastConnectedMs = millis();
    lastReassocMs = 0;

    // Suspend during OTA: a forced WiFi.begin() mid-download would brick the
    // pull.  NetworkWatchdog already gates its WiFi.reconnect() the same way.
    pluginManager->on("ota:update:start", [this](Event const &) { updating = true; });
    pluginManager->on("ota:update:end", [this](Event const &) { updating = false; });

    ESP_LOGI(LOG_TAG, "armed=%d grace=%lums backoff=%lums", armed, STA_DOWN_GRACE_MS, STA_REASSOC_BACKOFF_MS);
}

void WifiStaWatchdogPlugin::loop() {
    if (!armed || updating)
        return;

    const unsigned long now = millis();
    const wifi_mode_t mode = WiFi.getMode();
    if (mode == WIFI_MODE_APSTA) {
        retryFromHotspot(now);
        return;
    }
    if (mode == WIFI_MODE_AP || mode == WIFI_MODE_NULL)
        return;

    if (WiFi.status() == WL_CONNECTED) {
        lastConnectedMs = now;
        return;
    }

    if (now - lastConnectedMs < STA_DOWN_GRACE_MS)
        return;
    if (lastReassocMs != 0 && now - lastReassocMs < STA_REASSOC_BACKOFF_MS)
        return;

    forceReassoc();
    lastReassocMs = now;
}

void WifiStaWatchdogPlugin::forceReassoc() {
    // The SDK's auto-reconnect path consults a fixed reason-code whitelist
    // (WiFiGeneric::_isReconnectableReason); on unlisted codes (UniFi vendor
    // 168, ASSOC_LEAVE, etc) it stops retrying entirely.  An explicit
    // disconnect+begin re-enters the connect path regardless of reason.
    wifi_ap_record_t ap{};
    const bool haveAp = esp_wifi_sta_get_ap_info(&ap) == ESP_OK;
    ESP_LOGW(LOG_TAG, "STA down %lums; forcing reconnect (status=%d)", millis() - lastConnectedMs, (int)WiFi.status());
    if (haveAp) {
        ESP_LOGW(LOG_TAG, "  last AP: bssid=%02x:%02x:%02x:%02x:%02x:%02x rssi=%d ch=%u", ap.bssid[0], ap.bssid[1], ap.bssid[2],
                 ap.bssid[3], ap.bssid[4], ap.bssid[5], ap.rssi, ap.primary);
    }

    WiFi.disconnect(false); // reset state machine, keep stored wifi_config_t
    delay(50);
    WiFi.begin(ssid.c_str(), pass.c_str());
}

void WifiStaWatchdogPlugin::retryFromHotspot(unsigned long now) {
    // A retry got an IP, so the network works again. Switch to it once that interrupts nobody on the hotspot.
    if (WiFi.status() == WL_CONNECTED) {
        if (!controller->isActive() && !controller->isAutotuning() && WiFi.softAPgetStationNum() == 0)
            controller->switchToStation();
        return;
    }

    if (lastApRetryMs == 0)
        lastApRetryMs = now;
    // A try that has joined may take up to twice as long: it only waits for its IP address.
    const unsigned long sinceRetry = now - lastApRetryMs;
    wifi_ap_record_t ap;
    if (sinceRetry < AP_RETRY_MS || (sinceRetry < 2 * AP_RETRY_MS && esp_wifi_sta_get_ap_info(&ap) == ESP_OK))
        return;
    // A join moves the hotspot to the router's channel and takes radio time from the controller link.
    if (controller->isActive() || controller->isAutotuning() || WiFi.softAPgetStationNum() > 0)
        return;

    lastApRetryMs = now;
    ESP_LOGI(LOG_TAG, "On the hotspot; retrying %s", ssid.c_str());
    WiFi.begin(ssid.c_str(), pass.c_str());
}
