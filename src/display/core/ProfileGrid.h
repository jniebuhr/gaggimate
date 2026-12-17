#ifndef PROFILEGRID_H
#define PROFILEGRID_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

// Paging maths for the 2x2 profile selector grid. Kept free of Arduino/LVGL so it runs in native tests.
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

} // namespace profile_grid

#endif // PROFILEGRID_H
