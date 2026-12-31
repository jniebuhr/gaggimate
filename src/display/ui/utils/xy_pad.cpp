#include "xy_pad.h"

#include <cmath>
#include <cstdio>

namespace {

constexpr lv_coord_t THUMB_RADIUS = 21;
constexpr lv_coord_t THUMB_RADIUS_PRESSED = 25;
constexpr lv_coord_t MARKER_RADIUS = 4;
constexpr lv_coord_t FRAME_RADIUS = 14;
constexpr lv_coord_t TOUCH_MARGIN = 24; // a press may start this far outside the plot
constexpr float VALUE_STEP = 0.1f;

struct XYPad {
    XYPadConfig config;
    XYPadColors colors;
    XYPadCallback onChange;
    void *userData;
    float x = 0.0f;
    float y = 0.0f;
    float measuredX = 0.0f;
    bool touched = false;
    bool dragging = false;
};

XYPad *getPad(const lv_obj_t *obj) { return static_cast<XYPad *>(lv_obj_get_user_data(const_cast<lv_obj_t *>(obj))); }

lv_area_t plotArea(const lv_obj_t *obj, const XYPad &pad) {
    lv_area_t area = pad.config.plot;
    lv_area_move(&area, obj->coords.x1, obj->coords.y1);
    return area;
}

lv_point_t toPoint(const XYPad &pad, const lv_area_t &plot, float x, float y) {
    return {static_cast<lv_coord_t>(plot.x1 + lroundf(x / pad.config.maxX * (plot.x2 - plot.x1))),
            static_cast<lv_coord_t>(plot.y2 - lroundf(y / pad.config.maxY * (plot.y2 - plot.y1)))};
}

float snap(float value, float max) { return LV_CLAMP(0.0f, roundf(value / VALUE_STEP) * VALUE_STEP, max); }

void drawCircle(lv_draw_ctx_t *ctx, const lv_draw_rect_dsc_t &dsc, lv_point_t center, lv_coord_t radius) {
    const lv_area_t area = {static_cast<lv_coord_t>(center.x - radius), static_cast<lv_coord_t>(center.y - radius),
                            static_cast<lv_coord_t>(center.x + radius), static_cast<lv_coord_t>(center.y + radius)};
    lv_draw_rect(ctx, &dsc, &area);
}

void drawGrid(lv_draw_ctx_t *ctx, const XYPad &pad, const lv_area_t &plot) {
    lv_draw_rect_dsc_t frame;
    lv_draw_rect_dsc_init(&frame);
    frame.bg_opa = LV_OPA_TRANSP;
    frame.border_color = pad.colors.guide;
    frame.border_opa = LV_OPA_30;
    frame.border_width = 2;
    frame.radius = FRAME_RADIUS;
    lv_draw_rect(ctx, &frame, &plot);

    lv_draw_rect_dsc_t dot;
    lv_draw_rect_dsc_init(&dot);
    dot.bg_color = pad.colors.guide;
    dot.bg_opa = LV_OPA_30;
    dot.radius = LV_RADIUS_CIRCLE;
    for (float x = pad.config.gridStep; x < pad.config.maxX; x += pad.config.gridStep) {
        for (float y = pad.config.gridStep; y < pad.config.maxY; y += pad.config.gridStep)
            drawCircle(ctx, dot, toPoint(pad, plot, x, y), 2);
    }
}

void drawLabels(lv_draw_ctx_t *ctx, const XYPad &pad, const lv_area_t &plot) {
    lv_draw_label_dsc_t label;
    lv_draw_label_dsc_init(&label);
    label.font = pad.config.labelFont;
    label.color = pad.colors.guide;
    label.opa = LV_OPA_60;
    const lv_coord_t height = lv_font_get_line_height(pad.config.labelFont);
    char text[8];
    // Inside the frame, so the plot can use the full width; the last label of each axis stays clear of the corner.
    for (int value = pad.config.labelStep; value <= pad.config.maxY; value += pad.config.labelStep) {
        const lv_coord_t center = toPoint(pad, plot, 0.0f, value).y;
        const lv_coord_t top = LV_MAX(center - height / 2, plot.y1 + 8);
        snprintf(text, sizeof(text), "%d", value);
        label.align = LV_TEXT_ALIGN_LEFT;
        const lv_area_t area = {static_cast<lv_coord_t>(plot.x1 + 10), top, static_cast<lv_coord_t>(plot.x1 + 40),
                                static_cast<lv_coord_t>(top + height)};
        lv_draw_label(ctx, &label, &area, text, nullptr);
    }
    for (int value = pad.config.labelStep; value <= pad.config.maxX; value += pad.config.labelStep) {
        const lv_coord_t right = LV_MIN(toPoint(pad, plot, value, 0.0f).x + 20, plot.x2 - 10);
        snprintf(text, sizeof(text), "%d", value);
        label.align = value == pad.config.maxX ? LV_TEXT_ALIGN_RIGHT : LV_TEXT_ALIGN_CENTER;
        const lv_area_t area = {static_cast<lv_coord_t>(right - 40), static_cast<lv_coord_t>(plot.y2 - 8 - height), right,
                                static_cast<lv_coord_t>(plot.y2 - 8)};
        lv_draw_label(ctx, &label, &area, text, nullptr);
    }
}

void drawTarget(lv_draw_ctx_t *ctx, const XYPad &pad, const lv_area_t &plot) {
    const lv_point_t point = toPoint(pad, plot, pad.x, pad.y);

    lv_draw_rect_dsc_t zone;
    lv_draw_rect_dsc_init(&zone);
    zone.bg_opa = LV_OPA_10; // flat: a gradient this faint bands on RGB565
    zone.bg_color = lv_color_mix(pad.colors.x, pad.colors.y, LV_OPA_50);
    if (point.x > plot.x1 && point.y < plot.y2) {
        const lv_area_t area = {plot.x1, point.y, point.x, plot.y2};
        lv_draw_rect(ctx, &zone, &area);
    }

    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.width = 3;
    line.round_start = 1;
    line.round_end = 1;
    line.color = pad.colors.y;
    const lv_point_t left = {plot.x1, point.y};
    lv_draw_line(ctx, &line, &left, &point);
    line.color = pad.colors.x;
    const lv_point_t bottom = {point.x, plot.y2};
    lv_draw_line(ctx, &line, &bottom, &point);

    lv_draw_rect_dsc_t thumb;
    lv_draw_rect_dsc_init(&thumb);
    thumb.radius = LV_RADIUS_CIRCLE;
    thumb.bg_color = pad.colors.background;
    thumb.bg_opa = LV_OPA_COVER;
    thumb.border_color = pad.colors.thumb;
    thumb.border_width = 4;
    drawCircle(ctx, thumb, point, pad.dragging ? THUMB_RADIUS_PRESSED : THUMB_RADIUS);
    thumb.border_width = 0;
    thumb.bg_color = pad.colors.thumb;
    drawCircle(ctx, thumb, point, 3);
}

void drawMeasured(lv_draw_ctx_t *ctx, const XYPad &pad, const lv_area_t &plot) {
    lv_draw_rect_dsc_t marker;
    lv_draw_rect_dsc_init(&marker);
    marker.radius = LV_RADIUS_CIRCLE;
    marker.bg_color = pad.colors.x;
    marker.bg_opa = LV_OPA_COVER;
    drawCircle(ctx, marker, toPoint(pad, plot, pad.measuredX, 0.0f), MARKER_RADIUS);
}

// Everything the target draws lies between the plot's origin corner and the thumb.
lv_area_t targetBounds(const lv_obj_t *obj, const XYPad &pad) {
    const lv_area_t plot = plotArea(obj, pad);
    const lv_point_t point = toPoint(pad, plot, pad.x, pad.y);
    return {static_cast<lv_coord_t>(LV_MIN(plot.x1, point.x - THUMB_RADIUS_PRESSED) - 2),
            static_cast<lv_coord_t>(point.y - THUMB_RADIUS_PRESSED - 2),
            static_cast<lv_coord_t>(point.x + THUMB_RADIUS_PRESSED + 2),
            static_cast<lv_coord_t>(LV_MAX(plot.y2, point.y + THUMB_RADIUS_PRESSED) + 2)};
}

void setValue(lv_obj_t *obj, XYPad &pad, float x, float y) {
    const lv_area_t before = targetBounds(obj, pad);
    pad.x = x;
    pad.y = y;
    const lv_area_t after = targetBounds(obj, pad);
    lv_area_t dirty;
    _lv_area_join(&dirty, &before, &after); // one area per move keeps the flush count low
    lv_obj_invalidate_area(obj, &dirty);
}

void onPointer(lv_obj_t *obj, XYPad &pad, bool pressed) {
    lv_point_t point;
    lv_indev_get_point(lv_indev_get_act(), &point);
    const lv_area_t plot = plotArea(obj, pad);
    if (pressed) {
        lv_area_t touch = plot;
        lv_area_increase(&touch, TOUCH_MARGIN, TOUCH_MARGIN);
        if (!_lv_area_is_point_on(&touch, &point, 0))
            return; // a tap beside the plot must not jump the target
        pad.touched = true;
        pad.dragging = true;
    }
    if (!pad.dragging)
        return;
    const float x = snap(static_cast<float>(point.x - plot.x1) / (plot.x2 - plot.x1) * pad.config.maxX, pad.config.maxX);
    const float y = snap(static_cast<float>(plot.y2 - point.y) / (plot.y2 - plot.y1) * pad.config.maxY, pad.config.maxY);
    if (!pressed && x == pad.x && y == pad.y)
        return;
    setValue(obj, pad, x, y);
    if (pad.onChange != nullptr)
        pad.onChange(x, y, pad.userData);
}

void eventCb(lv_event_t *e) {
    lv_obj_t *obj = lv_event_get_target(e);
    XYPad *pad = getPad(obj);
    if (pad == nullptr)
        return;
    switch (lv_event_get_code(e)) {
    case LV_EVENT_DRAW_MAIN: {
        lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
        const lv_area_t plot = plotArea(obj, *pad);
        drawGrid(ctx, *pad, plot);
        drawLabels(ctx, *pad, plot);
        if (pad->touched) {
            drawTarget(ctx, *pad, plot);
            drawMeasured(ctx, *pad, plot);
        }
        break;
    }
    case LV_EVENT_PRESSED:
        onPointer(obj, *pad, true);
        break;
    case LV_EVENT_PRESSING:
        onPointer(obj, *pad, false);
        break;
    case LV_EVENT_RELEASED:
    case LV_EVENT_PRESS_LOST:
        pad->dragging = false;
        setValue(obj, *pad, pad->x, pad->y);
        break;
    case LV_EVENT_DELETE:
        lv_obj_set_user_data(obj, nullptr);
        delete pad;
        break;
    default:
        break;
    }
}

} // namespace

lv_obj_t *xy_pad_create(lv_obj_t *parent, const XYPadConfig &config, XYPadCallback onChange, void *userData) {
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, LV_PCT(100), LV_PCT(100));
    // Keep drags on the pad: no scrolling, no swipe gestures reaching the screen.
    lv_obj_clear_flag(obj,
                      static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN | LV_OBJ_FLAG_GESTURE_BUBBLE));
    lv_obj_add_flag(obj, static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_PRESS_LOCK));
    auto *pad = new XYPad();
    pad->config = config;
    pad->onChange = onChange;
    pad->userData = userData;
    lv_obj_set_user_data(obj, pad);
    lv_obj_add_event_cb(obj, eventCb, LV_EVENT_ALL, nullptr);
    return obj;
}

void xy_pad_set_colors(lv_obj_t *obj, const XYPadColors &colors) {
    getPad(obj)->colors = colors;
    lv_obj_invalidate(obj);
}

void xy_pad_set_measured_x(lv_obj_t *obj, float x) {
    XYPad *pad = getPad(obj);
    x = snap(x, pad->config.maxX);
    if (x == pad->measuredX)
        return;
    const lv_area_t plot = plotArea(obj, *pad);
    const lv_point_t before = toPoint(*pad, plot, pad->measuredX, 0.0f);
    const lv_point_t after = toPoint(*pad, plot, x, 0.0f);
    pad->measuredX = x;
    const lv_area_t dirty = {
        static_cast<lv_coord_t>(LV_MIN(before.x, after.x) - MARKER_RADIUS), static_cast<lv_coord_t>(before.y - MARKER_RADIUS),
        static_cast<lv_coord_t>(LV_MAX(before.x, after.x) + MARKER_RADIUS), static_cast<lv_coord_t>(before.y + MARKER_RADIUS)};
    lv_obj_invalidate_area(obj, &dirty);
}

void xy_pad_reset(lv_obj_t *obj) {
    XYPad *pad = getPad(obj);
    pad->x = 0.0f;
    pad->y = 0.0f;
    pad->measuredX = 0.0f;
    pad->touched = false;
    pad->dragging = false;
    lv_obj_invalidate(obj);
}

bool xy_pad_is_touched(const lv_obj_t *obj) { return getPad(obj)->touched; }
