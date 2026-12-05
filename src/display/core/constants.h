
#ifndef CONSTANTS_H
#define CONSTANTS_H

constexpr int PING_INTERVAL = 2000; // keepalive ping cadence (ms); feeds the controller's connection watchdog
constexpr int PROGRESS_INTERVAL = 100;
constexpr int HOT_WATER_SAFETY_DURATION_MS = 120000;
constexpr int STEAM_SAFETY_DURATION_MS = 600000;
constexpr int BREW_MIN_DURATION_MS = 5000;
constexpr int BREW_MAX_DURATION_MS = 300000;
constexpr int BREW_SAFETY_DURATION_MS = BREW_MAX_DURATION_MS;
constexpr double BREW_MIN_VOLUMETRIC = 5.0;
constexpr int DEFAULT_FLUSH_DURATION_S = 5;
constexpr int MAX_FLUSH_DURATION_S = 60;
constexpr int FLUSH_HOLD_MAX_DURATION_S = 60; // safety cap for hold-to-flush (flush duration 0)
constexpr int FLUSH_DRAIN_DURATION_S = 1;     // valve stays open this long after the flush pump stops
constexpr double BREW_MAX_VOLUMETRIC = 250.0;
constexpr int DEFAULT_STANDBY_TIMEOUT_MS = 900000;
constexpr int MIN_TEMP = 0;
constexpr int MAX_TEMP = 160;
constexpr int DEFAULT_TEMPERATURE_OFFSET = 0;
constexpr float DEFAULT_PRESSURE_OFFSET = 0.0f;
constexpr float DEFAULT_PRESSURE_SCALING = 16.0f;
constexpr char DEFAULT_PID[] = "58.397,1.027,249.055,0.0";
constexpr int DEFAULT_HEATER_HANDOVER_MS = 50;
constexpr int MIN_HEATER_HANDOVER_MS = 20;
constexpr int MAX_HEATER_HANDOVER_MS = 5000;
constexpr char DEFAULT_PUMP_MODEL_COEFFS[] = "10.205,5.521";
constexpr char DEFAULT_PUMP_SLIP_COEFFS[] = "0,0,0,0";
constexpr char DEFAULT_MDNS_NAME[] = "gaggimate";
constexpr char DEFAULT_OTA_CHANNEL[] = "latest";
constexpr char DEFAULT_TIMEZONE[] = "Europe/Rome";
constexpr char DEFAULT_HOME_ASSISTANT_TOPIC[] = "homeassistant";
constexpr float DEFAULT_STEAM_PUMP_PERCENTAGE = 4.f;
constexpr float DEFAULT_STEAM_PUMP_CUTOFF = 2.f;

constexpr float DEFAULT_COMMUTATION_GAIN = 0.7f;
constexpr float DEFAULT_CONVERGENCE_GAIN = 1.0f;
constexpr float DEFAULT_INTEGRAL_GAIN = 0.25f;

constexpr int MODE_STANDBY = 0;
constexpr int MODE_BREW = 1;
constexpr int MODE_STEAM = 2;
constexpr int MODE_WATER = 3;
constexpr int MODE_GRIND = 4;

// Alt Relay / SSR2 Function constants
constexpr int ALT_RELAY_NONE = 0;
constexpr int ALT_RELAY_GRIND = 1;
constexpr int ALT_RELAY_STEAM_BOILER = 2;

constexpr int WIFI_CONNECT_TIMEOUT_MS = 30000;
constexpr int DEFAULT_WIFI_AP_TIMEOUT_MS = 600000;
constexpr int DEFAULT_WIFI_AP_PASSWORD_LENGTH = 10; // generated AP password length (alphanumeric)
constexpr int WIFI_AP_PASSWORD_MIN_LENGTH = 8;      // WPA2 minimum passphrase length

// Station connect and AP-fallback retry: see Controller::connectStation() and Controller::loopApRetry().
constexpr unsigned long WIFI_SCAN_WAIT_MS = 5000;         // boot scan for the configured SSID
constexpr unsigned long WIFI_PINNED_CONNECT_MS = 8000;    // connect to the strongest AP (BSSID) first
constexpr unsigned long WIFI_FALLBACK_CONNECT_MS = 10000; // then let the driver choose the AP
constexpr unsigned long WIFI_AP_RETRY_BASE_MS = 180000;   // AP fallback: look for the home network every 3 min
constexpr unsigned long WIFI_AP_RETRY_MAX_MS = 3600000;   // back off to at most 60 min between retries
constexpr uint8_t WIFI_AP_RETRY_MAX_LEVEL = 5;            // 3, 6, 12, 24, 48 min, then the cap
constexpr unsigned long WIFI_AP_RETRY_SCAN_TIMEOUT_MS = 15000;
constexpr uint8_t WIFI_AP_RETRY_MAX_FAILURES = 5;       // stop retry restarts after 5 that did not connect
constexpr int32_t WIFI_AP_RETRY_MIN_RSSI = -80;         // do not restart for a weaker signal
constexpr unsigned long WIFI_AP_RETRY_IDLE_MS = 300000; // no restart within 5 min of a user action

#endif // CONSTANTS_H
