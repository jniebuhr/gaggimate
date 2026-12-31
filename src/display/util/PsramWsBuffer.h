#ifndef PSRAMWSBUFFER_H
#define PSRAMWSBUFFER_H

#include <ESPAsyncWebServer.h>
#include <esp_heap_caps.h>

// malloc() takes blocks from about this many bytes on from PSRAM. With the framework's 4 KB
// (CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL, fixed in its prebuilt libraries), the 1.5 KB TCP segments of a page load can use up
// the internal heap, and Wi-Fi cannot send again until a restart. Not lower: the I2C driver's state and the reference
// counts of shared_ptr are smaller blocks that have to stay in internal RAM.
// Above LittleFS's 512-byte caches: in PSRAM, every flash read walks the heap for a bounce buffer and trips the watchdog.
constexpr size_t MALLOC_PSRAM_FROM = 1024;

// AsyncWebSocket queues every outgoing message as a
// std::shared_ptr<std::vector<uint8_t>> with no allocator hook, so
// makeBuffer() lands any payload below MALLOC_PSRAM_FROM
// on the scarce internal heap — the 500 ms status broadcast alone
// churns it into fragmentation [GM-139]. Dropping the malloc-to-PSRAM
// threshold just while the payload vector is constructed routes it to PSRAM
// instead, with the heap allocator's built-in fallback to internal heap if
// PSRAM is exhausted. The window is a few µs; a concurrent malloc on another
// task at that moment merely lands in PSRAM too, which is harmless.
inline AsyncWebSocketSharedBuffer makePsramWsBuffer(size_t size) {
    heap_caps_malloc_extmem_enable(64);
    auto buffer = std::make_shared<std::vector<uint8_t>>(size);
    heap_caps_malloc_extmem_enable(MALLOC_PSRAM_FROM);
    return buffer;
}

#endif // PSRAMWSBUFFER_H
