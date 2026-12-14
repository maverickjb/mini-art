#ifndef MINI_ART_UI_INTERNAL_H
#define MINI_ART_UI_INTERNAL_H

#include <stddef.h>
#include <stdint.h>

int ui_open_display(void);
void ui_pump(uint32_t duration_ms);
/* Map glyphs missing from Montserrat (e.g. →) to ASCII for LVGL labels. */
void ui_display_text(const char *text, char *out, size_t cap);
/* Toast deadline: call from ui_run; clear pointer if screen is rebuilt. */
void ui_toast_poll(void);
void ui_hide_toast(void);
int ui_toast_is_showing(void);

#endif
