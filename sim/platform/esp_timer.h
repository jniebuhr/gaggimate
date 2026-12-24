// Host shim for esp_timer.h.
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
int64_t esp_timer_get_time(void); // microseconds since start (impl in arduino_shim.cpp)
#ifdef __cplusplus
}
#endif
