#include "platform_view.h"

#include "ui.h"

#include <stddef.h>

enum { PLATFORM_VIEW_MAP_CAP = 256 };

static void *map_java[PLATFORM_VIEW_MAP_CAP];
static PlatformView map_native[PLATFORM_VIEW_MAP_CAP];
static int map_count;

PlatformView platform_content_root(void)
{
    return ui_content_begin();
}

PlatformView platform_view_create_group(PlatformView parent, int horizontal)
{
    return ui_content_box(parent, horizontal);
}

PlatformView platform_view_create_pack(PlatformView parent, int horizontal)
{
    return ui_content_pack(parent, horizontal);
}

PlatformView platform_view_create_label(PlatformView parent, const char *text)
{
    return ui_content_label(parent, text);
}

PlatformView platform_view_create_label_styled(PlatformView parent, const char *text,
                                               uint32_t argb, float size, int gravity)
{
    return ui_content_label_styled(parent, text, argb, size, gravity);
}

PlatformView platform_view_create_button(PlatformView parent, const char *text, void *click_user)
{
    return ui_content_button(parent, text, click_user);
}

PlatformView platform_view_create_spacer(PlatformView parent)
{
    return ui_content_spacer(parent);
}

void platform_view_set_text(PlatformView view, const char *text)
{
    ui_content_set_text(view, text);
}

void platform_view_set_text_color(PlatformView view, uint32_t argb)
{
    ui_content_set_text_color(view, argb);
}

void platform_view_set_text_size(PlatformView view, float size)
{
    ui_content_set_text_size(view, size);
}

void platform_view_set_bg_color(PlatformView view, uint32_t argb)
{
    ui_content_set_background(view, argb);
}

void platform_view_set_radius(PlatformView view, float radius)
{
    ui_content_set_radius(view, radius);
}

void platform_view_set_padding(PlatformView view, int left, int top, int right, int bottom)
{
    ui_content_set_padding(view, left, top, right, bottom);
}

void platform_view_set_min_size(PlatformView view, int min_width, int min_height)
{
    ui_content_set_min_size(view, min_width, min_height);
}

void platform_view_set_layout(PlatformView view, int width, int height, int left, int top,
                              int right, int bottom, float weight)
{
    ui_content_apply_layout(view, width, height, left, top, right, bottom, weight);
}

void platform_view_set_gravity(PlatformView group, int gravity, int horizontal)
{
    ui_content_set_gravity(group, gravity, horizontal);
}

void platform_view_align_child(PlatformView parent, PlatformView child, int gravity)
{
    ui_content_align_child(parent, child, gravity);
}

void platform_view_apply_frame(PlatformView view, int left, int top, int width, int height,
                               int hidden)
{
    ui_content_apply_frame(view, left, top, width, height, hidden);
}

void platform_view_update_layout(void)
{
    ui_content_update_layout();
}

void platform_view_on_click(void (*fn)(void *user))
{
    ui_content_on_click(fn);
}

void platform_view_attach(void *java_view, PlatformView native)
{
    int i;

    if (java_view == NULL) {
        return;
    }
    for (i = 0; i < map_count; i++) {
        if (map_java[i] == java_view) {
            map_native[i] = native;
            return;
        }
    }
    if (map_count >= PLATFORM_VIEW_MAP_CAP) {
        return;
    }
    map_java[map_count] = java_view;
    map_native[map_count] = native;
    map_count++;
}

PlatformView platform_view_for(const void *java_view)
{
    int i;

    if (java_view == NULL) {
        return NULL;
    }
    for (i = 0; i < map_count; i++) {
        if (map_java[i] == java_view) {
            return map_native[i];
        }
    }
    return NULL;
}

void platform_view_reset_map(void)
{
    map_count = 0;
}

int platform_show_toast(const char *text, int32_t duration, int32_t gravity, int32_t x_offset,
                        int32_t y_offset)
{
    return ui_show_toast(text, duration, gravity, x_offset, y_offset);
}

void platform_hide_toast(void)
{
    ui_hide_toast();
}

void platform_set_title(const char *title)
{
    ui_set_title(title);
}

void platform_set_touch_handler(void (*fn)(float x, float y, int action))
{
    ui_set_touch_handler(fn);
}

int platform_display_is_open(void)
{
    return ui_display_is_open();
}

void platform_request_finish(void)
{
    ui_request_finish();
}

void platform_run(void)
{
    ui_run();
}

void platform_canvas_begin(void)
{
    ui_canvas_begin();
}

void platform_canvas_rect(float left, float top, float right, float bottom, uint32_t color,
                          uint32_t color1)
{
    ui_canvas_rect(left, top, right, bottom, color, color1);
}

void platform_canvas_round_rect(float left, float top, float right, float bottom, float radius,
                                uint32_t color, uint32_t color1)
{
    ui_canvas_round_rect(left, top, right, bottom, radius, color, color1);
}

void platform_canvas_line(float x1, float y1, float x2, float y2, float stroke, uint32_t color)
{
    ui_canvas_line(x1, y1, x2, y2, stroke, color);
}

void platform_canvas_text(const char *text, float x, float y, float size, uint32_t color)
{
    ui_canvas_text(text, x, y, size, color);
}

void platform_canvas_post(void)
{
    ui_canvas_post();
}

void platform_text_measure(const char *text, float size, int max_width, int *width, int *height)
{
    ui_text_measure(text, size, max_width, width, height);
}

void platform_font_metrics(float size, float *ascent, float *descent, float *top, float *bottom,
                           float *leading)
{
    ui_font_metrics(size, ascent, descent, top, bottom, leading);
}
