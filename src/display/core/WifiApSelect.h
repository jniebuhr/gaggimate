#ifndef WIFIAPSELECT_H
#define WIFIAPSELECT_H

#include <Arduino.h>

// Picks the strongest access point for the configured SSID (issue #1009).
// The driver's WIFI_CONNECT_AP_BY_SIGNAL sort is not reliable on multi-AP
// networks: the station joins the first match by channel order. These helpers
// scan for the SSID and return the BSSID and channel of the strongest AP, so
// the caller can connect to that AP directly.
namespace wifi_select {

struct ApChoice {
    bool found = false;
    uint8_t bssid[6] = {};
    int32_t channel = 0;
    int32_t rssi = -127;
    int matches = 0; // APs that send the SSID
};

// Registers the SCAN_DONE handler. Call it before WiFi.mode() starts the Wi-Fi event task.
void init();

// Starts a non-blocking active scan for one SSID. The results arrive through the
// Arduino SCAN_DONE handler. Returns false if the scan did not start.
bool startScan(const String &ssid);

// True when the scan that startScan() started has finished.
bool scanFinished();

// Reads the finished scan, picks the strongest AP that sends the SSID and frees the results.
ApChoice takeStrongest(const String &ssid);

// Blocking scan: starts a scan, waits up to timeoutMs and returns the strongest AP.
ApChoice scanStrongest(const String &ssid, unsigned long timeoutMs);

// Formats a BSSID as aa:bb:cc:dd:ee:ff for the log.
String formatBssid(const uint8_t *bssid);

} // namespace wifi_select

#endif // WIFIAPSELECT_H
