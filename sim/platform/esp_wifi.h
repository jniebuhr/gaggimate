// Host shim for esp_wifi.h: no radio in the simulator, WiFi.h fakes the connection.
#pragma once

#include "esp_err.h"
#include <stdint.h>

#define WIFI_PROTOCOL_11B 1
#define WIFI_PROTOCOL_11G 2
#define WIFI_PROTOCOL_11N 4

typedef enum { WIFI_IF_STA = 0, WIFI_IF_AP } wifi_interface_t;

enum { WIFI_REASON_ASSOC_LEAVE = 8 };

typedef struct {
    uint8_t bssid[6];
    int8_t rssi;
} wifi_ap_record_t;

static inline esp_err_t esp_wifi_connect(void) { return ESP_OK; }
static inline esp_err_t esp_wifi_set_protocol(wifi_interface_t ifx, uint8_t protocol_bitmap) {
    (void)ifx;
    (void)protocol_bitmap;
    return ESP_OK;
}
static inline esp_err_t esp_wifi_set_max_tx_power(int8_t power) {
    (void)power;
    return ESP_OK;
}
static inline esp_err_t esp_wifi_sta_get_ap_info(wifi_ap_record_t *ap_info) {
    (void)ap_info;
    return ESP_FAIL;
}
