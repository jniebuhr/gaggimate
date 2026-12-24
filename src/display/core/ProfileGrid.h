#ifndef PROFILEGRID_H
#define PROFILEGRID_H

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

// Paging and thumbnail maths for the 2x2 profile selector grid. Kept free of Arduino/LVGL so it runs in native tests.
namespace profile_grid {

constexpr int TILES = 4;
constexpr uint32_t TILE_SIZE = 150;
constexpr size_t TILE_PIXEL_BYTES = TILE_SIZE * TILE_SIZE * 2;

// Grid position -> index into loadedIds. loadedIds starts with the selected profile when it loaded; it goes
// first only when it is not a favorite, then the favorites follow in their saved order.
template <typename Id> std::vector<int> gridOrder(const std::vector<Id> &loadedIds, const std::vector<Id> &favoriteIds) {
    std::vector<int> order;
    order.reserve(loadedIds.size());
    if (!loadedIds.empty() && std::find(favoriteIds.begin(), favoriteIds.end(), loadedIds[0]) == favoriteIds.end())
        order.push_back(0);
    for (const auto &id : favoriteIds) {
        const auto it = std::find(loadedIds.begin(), loadedIds.end(), id);
        const int index = static_cast<int>(it - loadedIds.begin());
        if (it != loadedIds.end() && std::find(order.begin(), order.end(), index) == order.end())
            order.push_back(index);
    }
    return order;
}

inline int pageCount(int profiles) { return profiles <= 0 ? 0 : (profiles + TILES - 1) / TILES; }

inline int clampPage(int page, int profiles) {
    const int last = pageCount(profiles) - 1;
    if (page > last)
        page = last;
    return page < 0 ? 0 : page;
}

inline int pageStart(int page) { return page * TILES; }

inline int pageOf(int position) { return position < 0 ? 0 : position / TILES; }

// -1 for an empty slot on a partial last page.
inline int profileIndexForTile(int page, int slot, int profiles) {
    if (slot < 0 || slot >= TILES)
        return -1;
    const int index = pageStart(page) + slot;
    return index < profiles ? index : -1;
}

inline bool hasPrevPage(int page) { return page > 0; }

inline bool hasNextPage(int page, int profiles) { return page + 1 < pageCount(profiles); }

// Halves a square RGB565 image (2x2 box filter per channel), e.g. a 300x300 profile image into a 150x150 tile.
inline void downscaleHalf(const uint16_t *src, uint32_t srcSize, uint16_t *dst) {
    const uint32_t dstSize = srcSize / 2;
    for (uint32_t y = 0; y < dstSize; y++) {
        const uint16_t *row0 = src + (2 * y) * srcSize;
        const uint16_t *row1 = row0 + srcSize;
        for (uint32_t x = 0; x < dstSize; x++) {
            const std::array<uint16_t, 4> px = {row0[2 * x], row0[2 * x + 1], row1[2 * x], row1[2 * x + 1]};
            uint32_t r = 0;
            uint32_t g = 0;
            uint32_t b = 0;
            for (const uint16_t p : px) {
                r += (p >> 11) & 0x1F;
                g += (p >> 5) & 0x3F;
                b += p & 0x1F;
            }
            dst[y * dstSize + x] = static_cast<uint16_t>(((r / 4) << 11) | ((g / 4) << 5) | (b / 4));
        }
    }
}

} // namespace profile_grid

#endif // PROFILEGRID_H
