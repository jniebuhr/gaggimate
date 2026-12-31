#ifndef PROFILEIMAGE_H
#define PROFILEIMAGE_H

#include <Arduino.h>

// Profile images on the SD card: a 4-byte LVGL image header + 300x300 RGB565 (little endian), converted in the web UI.
// The web UI also uploads a 150x150 thumbnail in the same format for the profile grid.
namespace profile_image {

constexpr uint32_t SIZE = 300;
constexpr uint32_t THUMB_SIZE = 150;
constexpr uint32_t COLOR_FORMAT = 4; // LV_IMG_CF_TRUE_COLOR
constexpr uint32_t header(uint32_t size) { return COLOR_FORMAT | (size << 10) | (size << 21); }
constexpr size_t HEADER_BYTES = 4;
constexpr size_t fileBytes(uint32_t size) { return HEADER_BYTES + size * size * 2; }
constexpr uint32_t HEADER = header(SIZE);
constexpr size_t FILE_BYTES = fileBytes(SIZE);
constexpr uint32_t THUMB_HEADER = header(THUMB_SIZE);
constexpr size_t THUMB_FILE_BYTES = fileBytes(THUMB_SIZE);
constexpr const char *DIR = "/pi";

// Profile ids are UUIDs; anything else could escape the image directory.
inline bool isValidId(const String &id) {
    if (id.isEmpty() || id.length() > 64)
        return false;
    for (size_t i = 0; i < id.length(); i++) {
        const char c = id.charAt(i);
        if (!isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_')
            return false;
    }
    return true;
}

inline String path(const String &id) { return String(DIR) + "/" + id + ".bin"; }

// Not .bin: listProfileImages() treats every .bin file as a profile image.
inline String thumbPath(const String &id) { return String(DIR) + "/" + id + ".thm"; }

} // namespace profile_image

#endif // PROFILEIMAGE_H
