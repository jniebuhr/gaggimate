// Host shim for the raw NVS API: blobs go into the Preferences shim's JSON store as text.
#pragma once

#include "Preferences.h"
#include "esp_err.h"
#include <ArduinoJson.h>
#include <cerrno>
#include <cstdint>
#include <fstream>
#include <sys/stat.h>
#include <unistd.h>
#include <string>

typedef uint32_t nvs_handle_t;
typedef enum { NVS_READONLY, NVS_READWRITE } nvs_open_mode_t;

#define ESP_ERR_NVS_INVALID_HANDLE 0x1107

#define ESP_ERR_NVS_NOT_FOUND 0x1102
#define ESP_ERR_NVS_INVALID_LENGTH 0x110c

// The simulator tracks one open namespace at a time.
inline std::string &sim_nvs_namespace() {
    static std::string ns;
    return ns;
}

inline esp_err_t nvs_open(const char *name, nvs_open_mode_t, nvs_handle_t *out) {
    sim_nvs_namespace() = name ? name : "";
    *out = 1;
    return ESP_OK;
}

// Only a missing file or key permits UUID creation. Read errors must preserve the existing identity.
constexpr char identityPath[] = "sim_data/nvs/identity.json";
inline esp_err_t readIdentity(nvs_handle_t handle, JsonDocument &doc) {
    if (handle != 1 || sim_nvs_namespace() != "identity")
        return ESP_ERR_NVS_INVALID_HANDLE;
    struct stat status;
    if (::lstat(identityPath, &status) != 0)
        return errno == ENOENT ? ESP_ERR_NVS_NOT_FOUND : ESP_FAIL;
    if (!S_ISREG(status.st_mode))
        return ESP_FAIL;
    std::ifstream input(identityPath);
    if (deserializeJson(doc, input) || !doc.is<JsonObject>())
        return ESP_FAIL;
    input >> std::ws;
    return input.eof() && !input.bad() ? ESP_OK : ESP_FAIL;
}

inline esp_err_t nvs_get_str(nvs_handle_t handle, const char *key, char *out, size_t *length) {
    JsonDocument doc;
    const auto result = readIdentity(handle, doc);
    if (result != ESP_OK)
        return result;
    if (!doc[key].is<JsonVariant>())
        return ESP_ERR_NVS_NOT_FOUND;
    const auto value = doc[key].as<JsonString>();
    if (!value || value.size() != strlen(value.c_str()))
        return ESP_FAIL;
    if (out && *length <= value.size())
        return ESP_ERR_NVS_INVALID_LENGTH;
    *length = value.size() + 1;
    if (out)
        memcpy(out, value.c_str(), *length);
    return ESP_OK;
}

inline esp_err_t nvs_set_str(nvs_handle_t handle, const char *key, const char *value) {
    JsonDocument doc;
    const auto result = readIdentity(handle, doc);
    if (result != ESP_OK && result != ESP_ERR_NVS_NOT_FOUND)
        return result;
    doc[key] = value;
    if (doc.overflowed())
        return ESP_FAIL;
    ::mkdir("sim_data", 0755);
    ::mkdir("sim_data/nvs", 0755);
    std::string json;
    serializeJson(doc, json);
    auto tmp = std::string(identityPath) + ".XXXXXX";
    const int fd = ::mkstemp(tmp.data());
    if (fd < 0)
        return ESP_FAIL;
    const auto written = ::write(fd, json.data(), json.size());
    if (::close(fd) != 0 || written != static_cast<ssize_t>(json.size()) || rename(tmp.c_str(), identityPath) != 0) {
        ::unlink(tmp.c_str());
        return ESP_FAIL;
    }
    return ESP_OK;
}

// The firmware only stores NUL-terminated text this way, so the value is kept as a string.
inline esp_err_t nvs_set_blob(nvs_handle_t handle, const char *key, const void *value, size_t length) {
    if (handle != 1)
        return ESP_ERR_NVS_INVALID_HANDLE;
    Preferences prefs;
    prefs.begin(sim_nvs_namespace().c_str(), false);
    const char *text = static_cast<const char *>(value);
    prefs.putString(key, String(std::string(text, length && text[length - 1] == '\0' ? length - 1 : length).c_str()));
    prefs.end();
    return ESP_OK;
}

inline esp_err_t nvs_commit(nvs_handle_t) { return ESP_OK; }
inline void nvs_close(nvs_handle_t) {}
