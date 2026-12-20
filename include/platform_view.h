#ifndef MINI_ART_PLATFORM_VIEW_H
#define MINI_ART_PLATFORM_VIEW_H

#include <stdint.h>

/*
 * Platform display bridge (Layer 2).
 *
 * Framework natives call this header only — not ui.h / LVGL.
 * Content widget ops wrap the ui_content_* backend; toast/canvas/run are
 * other rendering surfaces that stay implemented under src/ui.
 *
 * Java View / TextView / ViewGroup own Android semantics; this layer mirrors
 * and drives the display backend.
 */
typedef void *PlatformView;

/* --- Content tree mirror (was ui_content_*; only platform may call ui_content_*) --- */
PlatformView platform_content_root(void);
PlatformView platform_view_create_group(PlatformView parent, int horizontal);
/* Wrap-content pack so a parent can center its children as a group. */
PlatformView platform_view_create_pack(PlatformView parent, int horizontal);
PlatformView platform_view_create_label(PlatformView parent, const char *text);
PlatformView platform_view_create_label_styled(PlatformView parent, const char *text,
                                               uint32_t argb, float size, int gravity);
PlatformView platform_view_create_button(PlatformView parent, const char *text, void *click_user);
PlatformView platform_view_create_spacer(PlatformView parent);

void platform_view_set_text(PlatformView view, const char *text);
void platform_view_set_text_color(PlatformView view, uint32_t argb);
void platform_view_set_text_size(PlatformView view, float size);
void platform_view_set_bg_color(PlatformView view, uint32_t argb);
void platform_view_set_radius(PlatformView view, float radius);
void platform_view_set_padding(PlatformView view, int left, int top, int right, int bottom);
void platform_view_set_min_size(PlatformView view, int min_width, int min_height);
/* width/height: MATCH_PARENT (-1), WRAP_CONTENT (-2), or px. Flex path only. */
void platform_view_set_layout(PlatformView view, int width, int height, int left, int top,
                              int right, int bottom, float weight);
/* gravity is an Android Gravity int; bit decode lives in the UI backend. Flex path only. */
void platform_view_set_gravity(PlatformView group, int gravity, int horizontal);
void platform_view_align_child(PlatformView parent, PlatformView child, int gravity);
/* Java frame in parent coordinates. Display layout is NONE. */
void platform_view_apply_frame(PlatformView view, int left, int top, int width, int height,
                               int hidden);
void platform_view_update_layout(void);

void platform_view_on_click(void (*fn)(void *user));

/*
 * Pair a Java View object (opaque host pointer) with its display node.
 * No Android semantics — pointer map only. Cleared on content reset.
 */
void platform_view_attach(void *java_view, PlatformView native);
PlatformView platform_view_for(const void *java_view);
void platform_view_reset_map(void);

/* --- Other display surfaces (toast / canvas / window loop) --- */
int platform_show_toast(const char *text, int32_t duration, int32_t gravity, int32_t x_offset,
                        int32_t y_offset);
void platform_hide_toast(void);
void platform_set_title(const char *title);
void platform_set_touch_handler(void (*fn)(float x, float y, int action));
int platform_display_is_open(void);
void platform_request_finish(void);
void platform_run(void);

void platform_canvas_begin(void);
void platform_canvas_rect(float left, float top, float right, float bottom, uint32_t color,
                          uint32_t color1);
void platform_canvas_round_rect(float left, float top, float right, float bottom, float radius,
                                uint32_t color, uint32_t color1);
void platform_canvas_line(float x1, float y1, float x2, float y2, float stroke, uint32_t color);
void platform_canvas_text(const char *text, float x, float y, float size, uint32_t color);
void platform_canvas_post(void);
/* Font query for Java TextView measure. Not a layout engine. */
void platform_text_measure(const char *text, float size, int max_width, int *width, int *height);
void platform_font_metrics(float size, float *ascent, float *descent, float *top, float *bottom,
                           float *leading);

#endif
