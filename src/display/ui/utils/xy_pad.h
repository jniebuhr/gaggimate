#ifndef XY_PAD_H
#define XY_PAD_H

#include <lvgl.h>

// Two-axis touch pad: hold and drag to pick an x/y pair, lifting the finger keeps the last value.
struct XYPadConfig {
    float maxX;
    float maxY;
    float gridStep; // distance between grid dots
    int labelStep;  // distance between axis labels
    lv_area_t plot; // plot area relative to the pad; leave room for the thumb around it
    const lv_font_t *labelFont;
};

struct XYPadColors {
    lv_color_t x;
    lv_color_t y;
    lv_color_t thumb;
    lv_color_t background;
    lv_color_t guide;
};

using XYPadCallback = void (*)(float x, float y, void *userData);

lv_obj_t *xy_pad_create(lv_obj_t *parent, const XYPadConfig &config, XYPadCallback onChange, void *userData);
void xy_pad_set_colors(lv_obj_t *pad, const XYPadColors &colors);
void xy_pad_set_measured_x(lv_obj_t *pad, float x); // small marker on the x axis
void xy_pad_reset(lv_obj_t *pad);                   // back to 0/0, thumb hidden until the next touch
bool xy_pad_is_touched(const lv_obj_t *pad);        // true once touched since the last reset

#endif // XY_PAD_H
