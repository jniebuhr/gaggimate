#ifndef WIFISTAWATCHDOGPLUGIN_H
#define WIFISTAWATCHDOGPLUGIN_H

#include "../core/Plugin.h"
#include <Arduino.h>

struct Event;

// Force STA reassociation when the station stays down. Controller already asks for
// another try after every disconnect, because arduino-esp32 skips vendor codes
// (UniFi 81, 168) and several 802.11 reasons. This starts over with a fresh join if
// those tries get nowhere.
// NetworkWatchdog only acts after WiFi is up; this covers the never-comes-back
// case. In the AP fallback (the boot join failed) it retries the home network in
// the background and switches to station mode in place once a retry gets an IP, so
// a router that was down or refusing at boot doesn't strand the display on its hotspot.
class WifiStaWatchdogPlugin : public Plugin {
  public:
    void setup(Controller *controller, PluginManager *pluginManager) override;
    void loop() override;

  private:
    static constexpr unsigned long STA_DOWN_GRACE_MS = 20000;
    static constexpr unsigned long STA_REASSOC_BACKOFF_MS = 30000;
    // Hotspot retries: the first one a minute after the fallback starts, then doubling up to ten minutes.
    static constexpr unsigned long AP_RETRY_FIRST_MS = 60000;
    static constexpr unsigned long AP_RETRY_MAX_MS = 600000;

    Controller *controller = nullptr;
    String ssid;
    String pass;
    unsigned long lastConnectedMs = 0;
    unsigned long lastReassocMs = 0;
    unsigned long apRetryDelayMs = 0; // 0 until the AP fallback is first seen
    unsigned long lastApRetryMs = 0;
    bool armed = false;
    bool updating = false;

    void forceReassoc();
    void retryFromHotspot(unsigned long now);
};

#endif // WIFISTAWATCHDOGPLUGIN_H
