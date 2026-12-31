#include "DisplayRotation.h"

#include <array>
#include <cmath>

namespace DisplayRotation {
namespace {

constexpr int FRAC_BITS = 16; // fixed-point fraction of the source coordinates while rendering
constexpr float DEG_TO_RAD = 3.14159265f / 180.0f;

struct State {
    int requested = 0; // last angle passed to setAngle()
    int angle = 0;     // applied angle; 0 if the buffers could not be allocated
    float cosA = 1.0f;
    float sinA = 0.0f;
    lv_color_t *out = nullptr; // rotated pixels of one panel area
    // Partial-mode drivers are switched to direct mode on one of their full-size buffers while rotated, so
    // LVGL keeps the whole unrotated frame there; these restore the original setup.
    bool switchedToDirect = false;
    lv_color_t *buf2 = nullptr;
};

State &state() {
    static State instance;
    return instance;
}

uint32_t screenPixels(const lv_disp_drv_t *drv) { return uint32_t(drv->hor_res) * drv->ver_res; }

// Sets up rotating: the output buffer, and direct mode for partial-mode drivers. False if that's not possible.
bool start(State &s, lv_disp_drv_t *drv) {
    lv_disp_draw_buf_t *drawBuf = drv->draw_buf;
    if (!drv->direct_mode && drawBuf->size < screenPixels(drv))
        return false; // direct mode needs a full-size buffer
    if (s.out == nullptr)
        s.out = static_cast<lv_color_t *>(lv_mem_alloc(screenPixels(drv) * sizeof(lv_color_t)));
    if (s.out == nullptr)
        return false;
    if (!drv->direct_mode) {
        s.buf2 = static_cast<lv_color_t *>(drawBuf->buf2);
        lv_disp_draw_buf_init(drawBuf, drawBuf->buf1, nullptr, drawBuf->size);
        drv->direct_mode = 1;
        s.switchedToDirect = true;
    }
    return true;
}

void stop(State &s, lv_disp_drv_t *drv) {
    if (s.switchedToDirect) {
        lv_disp_draw_buf_t *drawBuf = drv->draw_buf;
        lv_disp_draw_buf_init(drawBuf, drawBuf->buf1, s.buf2, drawBuf->size);
        drv->direct_mode = 0;
        s.switchedToDirect = false;
    }
    lv_mem_free(s.out);
    s.out = nullptr;
}

// The panel area covering the rotated logical area, one pixel larger for rounding, clipped to the panel.
bool panelArea(const State &s, const lv_area_t &logical, lv_coord_t w, lv_coord_t h, lv_area_t &panel) {
    const float cx = w / 2.0f;
    const float cy = h / 2.0f;
    const std::array<float, 2> xs = {logical.x1 - cx, logical.x2 + 1 - cx};
    const std::array<float, 2> ys = {logical.y1 - cy, logical.y2 + 1 - cy};
    float minX = INFINITY;
    float minY = INFINITY;
    float maxX = -INFINITY;
    float maxY = -INFINITY;
    for (float x : xs) {
        for (float y : ys) {
            const float px = cx + s.cosA * x - s.sinA * y;
            const float py = cy + s.sinA * x + s.cosA * y;
            minX = fminf(minX, px);
            maxX = fmaxf(maxX, px);
            minY = fminf(minY, py);
            maxY = fmaxf(maxY, py);
        }
    }
    const lv_area_t bounds = {lv_coord_t(floorf(minX) - 1), lv_coord_t(floorf(minY) - 1), lv_coord_t(ceilf(maxX)),
                              lv_coord_t(ceilf(maxY))};
    const lv_area_t screen = {0, 0, lv_coord_t(w - 1), lv_coord_t(h - 1)};
    return _lv_area_intersect(&panel, &bounds, &screen);
}

// Fills s.out with the panel area: each panel pixel takes the nearest pixel of the unrotated frame.
// -O2: the firmware is built with -Os; this loop runs for every rotated pixel.
__attribute__((optimize("O2"))) void render(const State &s, const lv_color_t *src, lv_coord_t w, lv_coord_t h,
                                            const lv_area_t &panel) {
    const float cx = w / 2.0f;
    const float cy = h / 2.0f;
    const auto one = float(1 << FRAC_BITS);
    const int32_t stepX = lroundf(s.cosA * one);
    const int32_t stepY = lroundf(-s.sinA * one);
    const lv_color_t background = lv_color_black();
    lv_color_t *dst = s.out;
    for (lv_coord_t y = panel.y1; y <= panel.y2; y++) {
        // Round at panel column 0 and step from there, so a panel pixel samples the same source
        // pixel whichever redrawn area covers it.
        const float dx = 0.5f - cx;
        const float dy = y + 0.5f - cy;
        int32_t sx = lroundf((cx + s.cosA * dx + s.sinA * dy) * one) + panel.x1 * stepX;
        int32_t sy = lroundf((cy - s.sinA * dx + s.cosA * dy) * one) + panel.x1 * stepY;
        for (lv_coord_t x = panel.x1; x <= panel.x2; x++) {
            const int32_t ix = sx >> FRAC_BITS;
            const int32_t iy = sy >> FRAC_BITS;
            *dst++ = (uint32_t(ix) < uint32_t(w) && uint32_t(iy) < uint32_t(h)) ? src[iy * w + ix] : background;
            sx += stepX;
            sy += stepY;
        }
    }
}

void pushRotated(const State &s, lv_disp_drv_t *drv, const lv_color_t *src, const lv_area_t &logical, const FlushFn &push) {
    lv_area_t panel;
    if (!panelArea(s, logical, drv->hor_res, drv->ver_res, panel))
        return;
    render(s, src, drv->hor_res, drv->ver_res, panel);
    push(drv, &panel, s.out);
}

} // namespace

void setAngle(int degrees) {
    State &s = state();
    if (degrees == s.requested)
        return;
    s.requested = degrees;
    lv_disp_t *disp = lv_disp_get_default();
    // shortcut: after a failed start the next try comes with a new setting or a restart, not on its own
    if (degrees != 0 && !start(s, disp->driver)) {
        LV_LOG_WARN("display rotation: not enough memory or no full-size draw buffer, showing the UI unrotated");
        degrees = 0;
    }
    if (degrees == 0)
        stop(s, disp->driver);
    if (degrees == s.angle)
        return;
    s.angle = degrees;
    s.cosA = cosf(degrees * DEG_TO_RAD);
    s.sinA = sinf(degrees * DEG_TO_RAD);
    lv_obj_invalidate(lv_disp_get_scr_act(disp)); // a new angle, or a switched buffer mode, needs a whole frame
}

int getAngle() { return state().angle; }

bool flush(lv_disp_drv_t *drv, const lv_area_t * /*area*/, lv_color_t *pixels, const FlushFn &push) {
    const State &s = state();
    if (s.angle == 0)
        return false;
    // Direct mode: pixels is LVGL's full-frame buffer, complete after the last flush of a refresh.
    if (!lv_disp_flush_is_last(drv))
        return true;
    if (!s.switchedToDirect) { // drivers in direct mode of their own (AMOLED) take whole frames only
        const lv_area_t screen = {0, 0, lv_coord_t(drv->hor_res - 1), lv_coord_t(drv->ver_res - 1)};
        pushRotated(s, drv, pixels, screen, push);
        return true;
    }
    // The areas LVGL redrew in this refresh; their rotated outlines are what changed on the panel.
    const lv_disp_t *disp = _lv_refr_get_disp_refreshing();
    for (uint16_t i = 0; i < disp->inv_p; i++) {
        if (!disp->inv_area_joined[i])
            pushRotated(s, drv, pixels, disp->inv_areas[i], push);
    }
    return true;
}

void toLogical(lv_point_t &point) {
    const State &s = state();
    if (s.angle == 0)
        return;
    lv_disp_t *disp = lv_disp_get_default();
    const float cx = lv_disp_get_hor_res(disp) / 2.0f;
    const float cy = lv_disp_get_ver_res(disp) / 2.0f;
    const float dx = point.x + 0.5f - cx;
    const float dy = point.y + 0.5f - cy;
    point.x = lv_coord_t(floorf(cx + s.cosA * dx + s.sinA * dy));
    point.y = lv_coord_t(floorf(cy - s.sinA * dx + s.cosA * dy));
}

} // namespace DisplayRotation
