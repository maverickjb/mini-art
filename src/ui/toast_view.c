#include "ui.h"

#include "ui_internal.h"

#include "lvgl.h"

#include <stdint.h>
#include <stdio.h>

/* One visible toast; latest show() replaces. Lifetime is a deadline polled from ui_run. */
static lv_obj_t *toast_label;
static uint32_t toast_shown_at;
static uint32_t toast_duration_ms;

/* Android Gravity bits → LVGL align. C only maps; defaults live on Toast.java. */
static lv_align_t align_for_gravity(int32_t gravity)
{
    int axis_h = gravity & 0x07;
    int axis_v = gravity & 0x70;

    if (axis_v == 0x10 && axis_h == 0x01) {
        return LV_ALIGN_CENTER;
    }
    if (axis_v == 0x30) {
        if (axis_h == 0x05) {
            return LV_ALIGN_TOP_RIGHT;
        }
        if (axis_h == 0x01) {
            return LV_ALIGN_TOP_MID;
        }
        return LV_ALIGN_TOP_LEFT;
    }
    if (axis_v == 0x50) {
        if (axis_h == 0x05) {
            return LV_ALIGN_BOTTOM_RIGHT;
        }
        if (axis_h == 0x01) {
            return LV_ALIGN_BOTTOM_MID;
        }
        return LV_ALIGN_BOTTOM_LEFT;
    }
    if (axis_h == 0x05) {
        return LV_ALIGN_RIGHT_MID;
    }
    if (axis_h == 0x01) {
        return LV_ALIGN_CENTER;
    }
    return LV_ALIGN_LEFT_MID;
}

void ui_hide_toast(void)
{
    if (toast_label == NULL) {
        return;
    }
    lv_obj_delete(toast_label);
    toast_label = NULL;
    toast_duration_ms = 0;
}

void ui_toast_poll(void)
{
    if (toast_label == NULL || toast_duration_ms == 0) {
        return;
    }
    if (lv_tick_elaps(toast_shown_at) >= toast_duration_ms) {
        ui_hide_toast();
    }
}

int ui_toast_is_showing(void)
{
    return toast_label != NULL;
}

int ui_show_toast(const char *text, int32_t duration, int32_t gravity, int32_t x_offset,
                  int32_t y_offset)
{
    uint32_t ms = duration == 1 ? 3500u : 2000u;
    lv_obj_t *label;
    lv_align_t align = align_for_gravity(gravity);
    int axis_v = gravity & 0x70;
    /* Android WindowManager: offset is from the gravity edge toward center.
     * LVGL BOTTOM align uses the opposite sign for the same on-screen move. */
    int32_t y = (axis_v == 0x50) ? -y_offset : y_offset;

    if (text == NULL || ui_open_display() != 0) {
        return -1;
    }
    /* Latest wins — drop any toast still counting down. */
    ui_hide_toast();
    label = lv_label_create(lv_screen_active());
    if (label == NULL) {
        return -1;
    }
    /*
     * Overlay only (same as Android Toast window): do not participate in the
     * content flex tree, so the activity layout stays unchanged.
     */
    lv_obj_set_flag(label, LV_OBJ_FLAG_FLOATING, true);
    lv_obj_set_flag(label, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
    {
        char shown[256];

        ui_display_text(text, shown, sizeof shown);
        lv_label_set_text(label, shown);
    }
    lv_obj_set_width(label, LV_SIZE_CONTENT);
    lv_obj_set_style_max_width(label, 320, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    /* Compact like framework toast — tall chrome sits on top of Tap Me. */
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_bg_color(label, lv_color_hex(0x333333), 0);
    lv_obj_set_style_bg_opa(label, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(label, 16, 0);
    lv_obj_set_style_pad_ver(label, 10, 0);
    lv_obj_set_style_radius(label, 12, 0);
    lv_obj_move_to_index(label, (int32_t)lv_obj_get_child_count(lv_obj_get_parent(label)) - 1);
    lv_obj_align(label, align, x_offset, y);
    toast_label = label;
    toast_shown_at = lv_tick_get();
    toast_duration_ms = ms;
    fprintf(stderr, "toast window: %s gravity=%#x offset=(%d,%d) (%u ms, non-blocking)\n", text,
            (unsigned)gravity, x_offset, y, ms);
    /* Return immediately; ui_run → ui_toast_poll removes the view at deadline. */
    return 0;
}
