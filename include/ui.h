#ifndef MINI_ART_UI_H
#define MINI_ART_UI_H

#include <stdint.h>

/*
 * Rendering backend (Layer 3: SDL / LVGL). Call only from src/platform and src/ui.
 * Framework code must use platform_view.h instead.
 */

/* duration is Toast.LENGTH_SHORT (0) or Toast.LENGTH_LONG (1).
 * gravity/x_offset/y_offset come from Toast Java fields (Android Gravity bits).
 * Returns immediately; duration is a deadline polled from ui_run (non-blocking). */
int ui_show_toast(const char *text, int32_t duration, int32_t gravity, int32_t x_offset,
                  int32_t y_offset);
void ui_hide_toast(void);

void *ui_content_begin(void);
void *ui_content_box(void *parent);
void ui_content_set_padding(void *obj, int left, int top, int right, int bottom);
void ui_content_set_min_size(void *obj, int min_width, int min_height);
void *ui_content_label(void *parent, const char *text);
void ui_content_set_background(void *obj, uint32_t argb);
void ui_content_set_radius(void *obj, float radius);
/* argb is the Android color. gravity uses the View Gravity axis bits. */
void *ui_content_label_styled(void *parent, const char *text, uint32_t argb, float size, int gravity);
void *ui_content_button(void *parent, const char *text, void *user);
/* Empty weighted/layout child (plain android.view.View spacer). */
void *ui_content_spacer(void *parent);
void ui_content_set_text(void *widget, const char *text);
void ui_content_set_text_color(void *widget, uint32_t argb);
void ui_content_set_text_size(void *widget, float size);
/* Copy a Java frame onto an LVGL object. Layout is NONE. */
void ui_content_apply_frame(void *widget, int left, int top, int width, int height, int hidden);
void ui_content_update_layout(void);
void ui_content_on_click(void (*fn)(void *user));
void ui_canvas_begin(void);
void ui_canvas_rect(float left, float top, float right, float bottom, uint32_t color,
                    uint32_t color1);
void ui_canvas_round_rect(float left, float top, float right, float bottom, float radius,
                          uint32_t color, uint32_t color1);
void ui_canvas_line(float x1, float y1, float x2, float y2, float stroke, uint32_t color);
void ui_canvas_text(const char *text, float x, float y, float size, uint32_t color);
void ui_canvas_post(void);
/* Glyph box for the Montserrat face that {@code size} selects. max_width < 0
 * leaves the line unbroken. Does not place views. */
void ui_text_measure(const char *text, float size, int max_width, int *width, int *height);
void ui_font_metrics(float size, float *ascent, float *descent, float *top, float *bottom,
                     float *leading);
void ui_set_title(const char *title);
void ui_set_touch_handler(void (*fn)(float x, float y, int action));
/* 1 if SDL/LVGL display was opened (toast or content). */
int ui_display_is_open(void);
/* Activity.finish: leave the loop once any toast deadline has passed. */
void ui_request_finish(void);
void ui_run(void);

#endif
