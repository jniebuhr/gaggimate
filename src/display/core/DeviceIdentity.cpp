#include "DeviceIdentity.h"
#include <esp_log.h>
#include <esp_system.h>
#include <nvs.h>

namespace {
constexpr char TAG[] = "DeviceIdentity";
constexpr char KEY[] = "deviceId";

bool check(esp_err_t result, const char *operation) {
    if (result == ESP_OK)
        return true;
    ESP_LOGE(TAG, "NVS %s failed: %s (0x%x)", operation, esp_err_to_name(result), static_cast<unsigned>(result));
    return false;
}
} // namespace

bool DeviceIdentity::begin(bool radioReady) {
    nvs_handle_t handle;
    if (!check(nvs_open("identity", NVS_READWRITE, &handle), "open"))
        return false;
    bool found = false;
    const bool ready = load(
        [handle, &found](char *value, size_t capacity) {
            size_t length = capacity;
            const auto result = nvs_get_str(handle, KEY, value, &length);
            if (result == ESP_ERR_NVS_NOT_FOUND)
                return ReadResult::Missing;
            if (!check(result, "read"))
                return ReadResult::Error;
            if (length != capacity) {
                ESP_LOGE(TAG, "Invalid stored UUID length; preserving existing value");
                return ReadResult::Error;
            }
            found = true;
            return ReadResult::Found;
        },
        [handle](const char *value) {
            return check(nvs_set_str(handle, KEY, value), "write") && check(nvs_commit(handle), "commit");
        },
        esp_random, radioReady);
    nvs_close(handle);
    if (found && !ready)
        ESP_LOGE(TAG, "Invalid stored UUIDv4; preserving existing value");
    return ready;
}
