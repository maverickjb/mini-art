#include "platform_view.h"

#include "ui.h"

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

void platform_view_set_text(PlatformView view, const char *text)
{
    ui_content_set_text(view, text);
}

void platform_view_set_text_color(PlatformView view, uint32_t argb)
{
    ui_content_set_text_color(view, argb);
}

void platform_view_set_bg_color(PlatformView view, uint32_t argb)
{
    ui_content_set_background(view, argb);
}

void platform_view_set_padding(PlatformView view, int left, int top, int right, int bottom)
{
    ui_content_set_padding(view, left, top, right, bottom);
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

void platform_view_on_click(void (*fn)(void *user))
{
    ui_content_on_click(fn);
}
