#ifndef STANDBYLOGO_H
#define STANDBYLOGO_H

#include <cstddef>
#include <cstdint>

// Custom standby logo in LittleFS: a 4-byte LVGL image header + one alpha byte per pixel, converted in the web UI.
// Only the shape is stored; the display draws it in the text color of the active theme, like the built-in logo.
namespace standby_logo {

constexpr uint32_t MAX_WIDTH = 400;
constexpr uint32_t MAX_HEIGHT = 200;  // keeps clear of the clock and the touch icon
constexpr uint32_t COLOR_FORMAT = 14; // LV_IMG_CF_ALPHA_8BIT
constexpr size_t HEADER_BYTES = 4;
constexpr size_t MAX_FILE_BYTES = HEADER_BYTES + MAX_WIDTH * MAX_HEIGHT;
constexpr const char *PATH = "/standby-logo.bin";
constexpr const char *TEMP_PATH = "/standby-logo.tmp";

constexpr uint32_t width(uint32_t header) { return (header >> 10) & 0x7ff; }
constexpr uint32_t height(uint32_t header) { return header >> 21; }
constexpr size_t pixelBytes(uint32_t header) { return static_cast<size_t>(width(header)) * height(header); }

// The low 10 bits are the color format plus bits that LVGL requires to be zero.
constexpr bool isValid(uint32_t header, size_t fileBytes) {
    return (header & 0x3ff) == COLOR_FORMAT && width(header) > 0 && width(header) <= MAX_WIDTH && height(header) > 0 &&
           height(header) <= MAX_HEIGHT && fileBytes == HEADER_BYTES + pixelBytes(header);
}

} // namespace standby_logo

#endif // STANDBYLOGO_H
