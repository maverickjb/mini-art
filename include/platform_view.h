#ifndef MINI_ART_PLATFORM_VIEW_H
#define MINI_ART_PLATFORM_VIEW_H

#include <stdint.h>

/*
 * Platform display bridge (Layer 2).
 *
 * These are rendering operations for native display nodes — not Android
 * Framework APIs. Java View / TextView / ViewGroup own semantics; this layer
 * only creates and updates the mirror used by the rendering backend (LVGL).
 */
typedef void *PlatformView;

PlatformView platform_content_root(void);
PlatformView platform_view_create_group(PlatformView parent, int horizontal);
/* Wrap-content pack so a parent can center its children as a group. */
PlatformView platform_view_create_pack(PlatformView parent, int horizontal);
PlatformView platform_view_create_label(PlatformView parent, const char *text);
PlatformView platform_view_create_label_styled(PlatformView parent, const char *text,
                                               uint32_t argb, float size, int gravity);
PlatformView platform_view_create_button(PlatformView parent, const char *text, void *click_user);

void platform_view_set_text(PlatformView view, const char *text);
void platform_view_set_text_color(PlatformView view, uint32_t argb);
void platform_view_set_bg_color(PlatformView view, uint32_t argb);
void platform_view_set_padding(PlatformView view, int left, int top, int right, int bottom);
/* width/height: MATCH_PARENT (-1), WRAP_CONTENT (-2), or px. */
void platform_view_set_layout(PlatformView view, int width, int height, int left, int top,
                              int right, int bottom, float weight);
void platform_view_set_gravity(PlatformView group, int gravity, int horizontal);
void platform_view_align_child(PlatformView parent, PlatformView child, int gravity);

void platform_view_on_click(void (*fn)(void *user));

/*
 * Pair a Java View object (opaque host pointer) with its display node.
 * No Android semantics — pointer map only. Cleared on content reset.
 */
void platform_view_attach(void *java_view, PlatformView native);
PlatformView platform_view_for(const void *java_view);
void platform_view_reset_map(void);

#endif
