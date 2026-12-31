#ifndef PROFILEIMAGE_H
#define PROFILEIMAGE_H

#include "ProfileId.h"
#include <Arduino.h>

// Profile images on the SD card: a 4-byte LVGL image header + 300x300 RGB565 (little endian), converted in the web UI.
namespace profile_image {

constexpr uint32_t SIZE = 300;
constexpr uint32_t COLOR_FORMAT = 4; // LV_IMG_CF_TRUE_COLOR
constexpr uint32_t HEADER = COLOR_FORMAT | (SIZE << 10) | (SIZE << 21);
constexpr size_t HEADER_BYTES = 4;
constexpr size_t FILE_BYTES = HEADER_BYTES + SIZE * SIZE * 2;
constexpr const char *DIR = "/pi";

inline bool isValidId(const String &id) { return isValidProfileId({id.c_str(), id.length()}); }

inline String path(const String &id) { return String(DIR) + "/" + id + ".bin"; }

} // namespace profile_image

#endif // PROFILEIMAGE_H
