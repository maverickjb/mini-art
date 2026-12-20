#include "native_activity_internal.h"
#include "platform_view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Bind / sync: mirror an already-built Java View tree to PlatformView / LVGL.
 * Ownership: docs/inflate-boundary.md — does not inflate; does not grow inflate logic.
 * Display placement comes from Java frames (layout NONE). Flex helpers stay in
 * the UI backend and are unused by this path.
 */

enum { VIEW_INVISIBLE = 4, VIEW_GONE = 8 };

static int text_view_style(const JavaObject *view, uint32_t *color, float *size, int *gravity,
                           uint32_t *background, int *has_background)
{
    JValue stored;

    if (!java_object_has_field(view, NULL, "textColor") && !java_object_has_field(view, NULL, "textSize") &&
        !java_object_has_field(view, NULL, "gravity") && !java_object_has_field(view, NULL, "backgroundColor")) {
        return 0;
    }
    /* Unset textColor stays the platform default (white). 0 is only black after Java writes it. */
    *color = 0xffffffffu;
    *size = 28.0f;
    *gravity = 0;
    *background = 0;
    *has_background = 0;
    if (java_object_has_field(view, NULL, "textColor")) {
        java_object_get_field(view, NULL, "textColor", &stored);
        *color = (uint32_t)stored.i;
    }
    if (java_object_has_field(view, NULL, "textSize")) {
        java_object_get_field(view, NULL, "textSize", &stored);
        *size = stored.f;
    }
    if (java_object_has_field(view, NULL, "gravity")) {
        java_object_get_field(view, NULL, "gravity", &stored);
        *gravity = stored.i;
    }
    if (java_object_has_field(view, NULL, "backgroundColor")) {
        java_object_get_field(view, NULL, "backgroundColor", &stored);
        *background = (uint32_t)stored.i;
        /* 0 means unset — View.backgroundColor defaults to 0. */
        *has_background = (*background != 0);
    }
    return 1;
}

static int view_is_group(Runtime *rt, const JavaObject *view)
{
    const char *class_desc = java_object_class(view);

    return class_desc != NULL &&
           runtime_is_assignable(rt, class_desc, "Landroid/view/ViewGroup;") != 0;
}

/* Subclasses (AppCompatButton / CompatButton) must mirror as Button, not vanish. */
static int view_is_button(Runtime *rt, const char *class_desc)
{
    return class_desc != NULL &&
           runtime_is_assignable(rt, class_desc, "Landroid/widget/Button;") != 0;
}

static int view_is_text_view(Runtime *rt, const char *class_desc)
{
    return class_desc != NULL &&
           runtime_is_assignable(rt, class_desc, "Landroid/widget/TextView;") != 0;
}

static int invoke_virtual(Runtime *rt, JavaObject *object, const char *name, const char *proto,
                          JValue *result)
{
    ArtMethod *method;
    JValue args[1];

    if (rt == NULL || !java_object_check(object)) {
        return -1;
    }
    method = runtime_resolve_virtual(rt, java_object_class(object), name, proto);
    if (method == NULL) {
        method = runtime_find_method(rt, java_object_class(object), name, proto);
    }
    if (method == NULL) {
        return -1;
    }
    memset(args, 0, sizeof(args));
    args[0].l = object;
    return runtime_invoke(rt, method, args, result);
}

/* AppCompat tints the installed drawable after View construction. */
static void refresh_view_background(Runtime *rt, JavaObject *view)
{
    JValue background;
    JValue color;
    JValue radius;
    JValue stored;

    memset(&background, 0, sizeof(background));
    if (invoke_virtual(rt, view, "getBackground", "()Landroid/graphics/drawable/Drawable;",
                       &background) != 0 ||
        !java_object_check(background.l)) {
        return;
    }
    invoke_virtual(rt, view, "applyBackgroundDrawable", "()V", NULL);
    memset(&color, 0, sizeof(color));
    memset(&radius, 0, sizeof(radius));
    if (invoke_virtual(rt, background.l, "getResolvedColor", "()I", &color) == 0 && color.i != 0) {
        memset(&stored, 0, sizeof(stored));
        stored.i = color.i;
        java_object_set_field(view, NULL, "backgroundColor", stored);
    }
    if (invoke_virtual(rt, background.l, "getResolvedCornerRadius", "()F", &radius) == 0 &&
        radius.f > 0.0f) {
        memset(&stored, 0, sizeof(stored));
        stored.f = radius.f;
        java_object_set_field(view, NULL, "cornerRadius", stored);
    }
}

static int field_int(const JavaObject *object, const char *name, int32_t *out)
{
    JValue link;

    memset(&link, 0, sizeof(link));
    if (java_object_get_field(object, NULL, name, &link) != 0) {
        return -1;
    }
    *out = link.i;
    return 0;
}

static void apply_view_padding(PlatformView widget, const JavaObject *view)
{
    int32_t left = 0;
    int32_t top = 0;
    int32_t right = 0;
    int32_t bottom = 0;

    field_int(view, "mPaddingLeft", &left);
    field_int(view, "mPaddingTop", &top);
    field_int(view, "mPaddingRight", &right);
    field_int(view, "mPaddingBottom", &bottom);
    platform_view_set_padding(widget, left, top, right, bottom);
}

static void sync_leaf(Runtime *rt, PlatformView parent, JavaObject *view, const char *class_desc)
{
    PlatformView widget;
    uint32_t color;
    uint32_t background = 0;
    float size;
    int gravity;
    int has_background;
    char *label = native_views_text_utf8(view);
    const char *text = label != NULL ? label : "";

    if (view_is_button(rt, class_desc)) {
        widget = platform_view_create_button(parent, text, view);
        refresh_view_background(rt, view);
        /* Mirror only colors Java actually wrote (AttributeSet / style bag). */
        if (text_view_style(view, &color, &size, &gravity, &background, &has_background)) {
            /* Java wrote the color, including 0 after theme resolve. */
            if (java_object_has_field(view, NULL, "textColor")) {
                platform_view_set_text_color(widget, color);
            }
            if (size > 0.0f) {
                platform_view_set_text_size(widget, size);
            }
            if (has_background) {
                platform_view_set_bg_color(widget, background);
            }
            fprintf(stderr, "button text %#x size=%g\n", color, (double)size);
        }
        {
            JValue radius;
            memset(&radius, 0, sizeof(radius));
            if (java_object_get_field(view, NULL, "cornerRadius", &radius) == 0 && radius.f > 0.0f) {
                platform_view_set_radius(widget, radius.f);
                fprintf(stderr, "button background %#x radius=%g\n", background, (double)radius.f);
            } else if (has_background) {
                fprintf(stderr, "button background %#x\n", background);
            }
        }
        apply_view_padding(widget, view);
    } else if (text_view_style(view, &color, &size, &gravity, &background, &has_background)) {
        widget = platform_view_create_label_styled(parent, text, color, size, gravity);
        if (has_background) {
            platform_view_set_bg_color(widget, background);
        }
        fprintf(stderr, "label text %#x size=%g\n", color, (double)size);
        apply_view_padding(widget, view);
    } else {
        widget = platform_view_create_label(parent, text);
        apply_view_padding(widget, view);
    }
    free(label);
    platform_view_attach(view, widget);
}

static void sync_subtree(Runtime *rt, PlatformView parent, JavaObject *view)
{
    const char *class_desc;
    int32_t count;
    int32_t i;

    if (rt == NULL || !java_object_check(view)) {
        return;
    }
    class_desc = java_object_class(view);
    /* Button before TextView: Button ⊆ TextView; subclasses (CompatButton) too. */
    if (view_is_button(rt, class_desc) || view_is_text_view(rt, class_desc)) {
        sync_leaf(rt, parent, view, class_desc);
        return;
    }
    /* Plain View: layout spacer (e.g. weighted invisible sibling of Tap Me). */
    if (strcmp(class_desc, "Landroid/view/View;") == 0) {
        PlatformView spacer = platform_view_create_spacer(parent);

        platform_view_attach(view, spacer);
        return;
    }
    if (!view_is_group(rt, view)) {
        return;
    }
    {
        int32_t bg = 0;
        /* Orientation is unused: Java already placed children. Flex stays compiled. */
        PlatformView box = platform_view_create_group(parent, 0);

        platform_view_attach(view, box);
        /*
         * Group padding is already in child Java frames. LVGL adds parent
         * padding to child x/y, so keep the display group at pad 0.
         */
        platform_view_set_padding(box, 0, 0, 0, 0);
        if (field_int(view, "backgroundColor", &bg) == 0 &&
            java_object_has_field(view, NULL, "backgroundColor") && bg != 0) {
            platform_view_set_bg_color(box, (uint32_t)bg);
        }
        if (view_group_child_count(rt, view, &count) != 0) {
            return;
        }
        for (i = 0; i < count; i++) {
            sync_subtree(rt, box, view_group_child_at(rt, view, i));
        }
    }
}

void platform_sync_tree(Runtime *rt, PlatformView parent, JavaObject *root)
{
    sync_subtree(rt, parent, root);
}

void platform_mirror_frames(Runtime *rt, JavaObject *view)
{
    PlatformView widget;
    const char *class_desc;
    int32_t left = 0;
    int32_t top = 0;
    int32_t right = 0;
    int32_t bottom = 0;
    int32_t visibility = 0;
    int32_t count = 0;
    int32_t i;
    int hidden;

    if (rt == NULL || !java_object_check(view)) {
        return;
    }
    widget = platform_view_for(view);
    class_desc = java_object_class(view);
    field_int(view, "mLeft", &left);
    field_int(view, "mTop", &top);
    field_int(view, "mRight", &right);
    field_int(view, "mBottom", &bottom);
    field_int(view, "mVisibility", &visibility);
    hidden = (visibility == VIEW_INVISIBLE || visibility == VIEW_GONE);
    if (widget != NULL) {
        if (view_is_group(rt, view) && !view_is_button(rt, class_desc) &&
            !view_is_text_view(rt, class_desc)) {
            platform_view_set_padding(widget, 0, 0, 0, 0);
        } else if (view_is_button(rt, class_desc) || view_is_text_view(rt, class_desc)) {
            apply_view_padding(widget, view);
        }
        platform_view_apply_frame(widget, left, top, right - left, bottom - top, hidden);
    }
    if (class_desc == NULL ||
        runtime_is_assignable(rt, class_desc, "Landroid/view/ViewGroup;") == 0) {
        return;
    }
    if (view_group_child_count(rt, view, &count) != 0) {
        return;
    }
    for (i = 0; i < count; i++) {
        platform_mirror_frames(rt, view_group_child_at(rt, view, i));
    }
}

void platform_sync_view_display(JavaObject *view)
{
    PlatformView widget;
    char *utf8;
    JValue stored;
    Runtime *rt = native_activity_runtime();

    widget = platform_view_for(view);
    if (widget == NULL || !java_object_check(view)) {
        return;
    }
    if (rt != NULL) {
        refresh_view_background(rt, view);
    }
    if (java_object_has_field(view, NULL, "text")) {
        utf8 = native_views_text_utf8(view);
        platform_view_set_text(widget, utf8 != NULL ? utf8 : "");
        free(utf8);
    }
    if (java_object_has_field(view, NULL, "textColor")) {
        memset(&stored, 0, sizeof(stored));
        if (java_object_get_field(view, NULL, "textColor", &stored) == 0) {
            platform_view_set_text_color(widget, (uint32_t)stored.i);
        }
    } else if (java_object_has_field(view, NULL, "text") ||
               java_object_has_field(view, NULL, "textSize")) {
        platform_view_set_text_color(widget, 0xffffffffu);
    }
    if (java_object_has_field(view, NULL, "textSize")) {
        memset(&stored, 0, sizeof(stored));
        if (java_object_get_field(view, NULL, "textSize", &stored) == 0 && stored.f > 0.0f) {
            platform_view_set_text_size(widget, stored.f);
        }
    }
    if (java_object_has_field(view, NULL, "backgroundColor")) {
        memset(&stored, 0, sizeof(stored));
        if (java_object_get_field(view, NULL, "backgroundColor", &stored) == 0 && stored.i != 0) {
            platform_view_set_bg_color(widget, (uint32_t)stored.i);
        }
    }
    if (java_object_has_field(view, NULL, "cornerRadius")) {
        memset(&stored, 0, sizeof(stored));
        if (java_object_get_field(view, NULL, "cornerRadius", &stored) == 0 && stored.f > 0.0f) {
            platform_view_set_radius(widget, stored.f);
        }
    }
}
