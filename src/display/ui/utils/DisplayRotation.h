#pragma once

#include <functional>
#include <lvgl.h>

// Fine-angle UI rotation to compensate a touchscreen mounted slightly askew (#1066).
// LVGL renders the UI unrotated, exactly as at 0°. The display flush rotates the changed
// regions onto the panel, and touch points are rotated back before LVGL sees them.
// While rotated, a partial-mode driver runs in direct mode on one of its draw buffers, which
// must be full-size. At 0° nothing is rotated, no memory is held and the driver setup is untouched.
// Not thread-safe: call from the LVGL task only.
namespace DisplayRotation {

using FlushFn = std::function<void(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *pixels)>;

// Degrees, positive = clockwise. Expects a validated value (Settings clamps the stored offset).
// A change redraws the whole screen.
void setAngle(int degrees);
int getAngle();

// Call from the display's flush callback. Returns false at 0° (flush as usual). Otherwise, on the
// last flush of a refresh, pushes the rotated changed regions with push.
// The caller still calls lv_disp_flush_ready().
bool flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *pixels, const FlushFn &push);

// Turns a touch point on the panel into the point of the unrotated UI under it.
void toLogical(lv_point_t &point);

} // namespace DisplayRotation
