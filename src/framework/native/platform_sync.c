#include "native_activity_internal.h"
#include "platform_view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Bind / sync: mirror an already-built Java View tree to PlatformView / LVGL.
 * Ownership: docs/inflate-boundary.md — does not inflate; does not grow inflate logic.
 */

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

static int linear_is_horizontal(const JavaObject *view)
{
    JValue link;
    const char *class_desc = java_object_class(view);

    if (class_desc == NULL || strcmp(class_desc, "Landroid/widget/LinearLayout;") != 0) {
        return 0;
    }
    memset(&link, 0, sizeof(link));
    if (java_object_get_field(view, NULL, "mOrientation", &link) != 0) {
        return 0;
    }
    return link.i == 0;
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

static void apply_view_min_size(PlatformView widget, const JavaObject *view)
{
    int32_t min_width = 0;
    int32_t min_height = 0;

    field_int(view, "mMinWidth", &min_width);
    field_int(view, "mMinHeight", &min_height);
    platform_view_set_min_size(widget, min_width, min_height);
}

static int layout_params_size(const JavaObject *view, int32_t *width, int32_t *height)
{
    JValue stored;
    JavaObject *params;

    *width = -2;
    *height = -2;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(view, NULL, "mLayoutParams", &stored) != 0 ||
        !java_object_check(stored.l)) {
        return -1;
    }
    params = stored.l;
    field_int(params, "width", width);
    field_int(params, "height", height);
    return 0;
}

static void apply_layout_params(PlatformView widget, const JavaObject *view)
{
    JValue stored;
    JavaObject *params;
    int32_t width = -2;
    int32_t height = -2;
    int32_t left = 0;
    int32_t top = 0;
    int32_t right = 0;
    int32_t bottom = 0;
    float weight = 0.0f;

    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(view, NULL, "mLayoutParams", &stored) != 0 ||
        !java_object_check(stored.l)) {
        return;
    }
    params = stored.l;
    field_int(params, "width", &width);
    field_int(params, "height", &height);
    field_int(params, "leftMargin", &left);
    field_int(params, "topMargin", &top);
    field_int(params, "rightMargin", &right);
    field_int(params, "bottomMargin", &bottom);
    memset(&stored, 0, sizeof(stored));
    if (java_object_has_field(params, NULL, "weight") &&
        java_object_get_field(params, NULL, "weight", &stored) == 0) {
        weight = stored.f;
    }
    platform_view_set_layout(widget, width, height, left, top, right, bottom, weight);
}

/* Child android:layout_gravity from MarginLayoutParams.gravity; -1 if unset. */
static int layout_params_gravity(const JavaObject *view, int32_t *gravity)
{
    JValue stored;
    JavaObject *params;

    *gravity = -1;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(view, NULL, "mLayoutParams", &stored) != 0 ||
        !java_object_check(stored.l)) {
        return -1;
    }
    params = stored.l;
    if (!java_object_has_field(params, NULL, "gravity")) {
        return -1;
    }
    return field_int(params, "gravity", gravity);
}

/*
 * FrameLayout: place children with layout_gravity.
 * Use flex pack when all children share one gravity (survives 0dp+weight sizing).
 * Mixed gravities fall back to absolute align after a layout pass.
 */
static void frame_align_children(Runtime *rt, PlatformView box, JavaObject *frame)
{
    int32_t count;
    int32_t i;
    int32_t shared = -2;

    if (view_group_child_count(rt, frame, &count) != 0 || count <= 0) {
        return;
    }
    for (i = 0; i < count; i++) {
        JavaObject *child = view_group_child_at(rt, frame, i);
        int32_t gravity = -1;

        if (!java_object_check(child)) {
            continue;
        }
        layout_params_gravity(child, &gravity);
        if (gravity < 0) {
            gravity = 0x30; /* top|start */
        }
        if (shared == -2) {
            shared = gravity;
        } else if (shared != gravity) {
            shared = -1;
        }
    }
    if (shared >= 0) {
        /* Column flex: vertical = main, horizontal = cross. */
        platform_view_set_gravity(box, shared, 0);
        return;
    }
    for (i = 0; i < count; i++) {
        JavaObject *child = view_group_child_at(rt, frame, i);
        PlatformView child_view;
        int32_t gravity = -1;

        if (!java_object_check(child)) {
            continue;
        }
        child_view = platform_view_for(child);
        if (child_view == NULL) {
            continue;
        }
        layout_params_gravity(child, &gravity);
        if (gravity < 0) {
            gravity = 0x30;
        }
        platform_view_align_child(box, child_view, gravity);
    }
}

static void sync_leaf(Runtime *rt, PlatformView parent, JavaObject *view, const char *class_desc)
{
    PlatformView widget;
    uint32_t color;
    uint32_t background;
    float size;
    int gravity;
    int has_background;
    char *label = native_views_text_utf8(view);
    const char *text = label != NULL ? label : "";

    if (view_is_button(rt, class_desc)) {
        widget = platform_view_create_button(parent, text, view);
        /* Mirror only colors Java actually wrote (AttributeSet / style bag). */
        if (text_view_style(view, &color, &size, &gravity, &background, &has_background)) {
            if (color != 0) {
                platform_view_set_text_color(widget, color);
            }
            if (has_background) {
                platform_view_set_bg_color(widget, background);
            }
        }
    } else if (text_view_style(view, &color, &size, &gravity, &background, &has_background)) {
        widget = platform_view_create_label_styled(parent, text, color, size, gravity);
        if (has_background) {
            platform_view_set_bg_color(widget, background);
        }
    } else {
        widget = platform_view_create_label(parent, text);
    }
    free(label);
    apply_layout_params(widget, view);
    apply_view_min_size(widget, view);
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

        apply_layout_params(spacer, view);
        apply_view_min_size(spacer, view);
        platform_view_attach(view, spacer);
        return;
    }
    if (!view_is_group(rt, view)) {
        return;
    }
    {
        int horizontal = linear_is_horizontal(view);
        int32_t gravity = 0;
        int32_t bg = 0;
        PlatformView box = platform_view_create_group(parent, horizontal);
        PlatformView child_parent = box;

        platform_view_attach(view, box);
        field_int(view, "mGravity", &gravity);
        platform_view_set_gravity(box, gravity, horizontal);
        apply_view_padding(box, view);
        apply_view_min_size(box, view);
        if (field_int(view, "backgroundColor", &bg) == 0 &&
            java_object_has_field(view, NULL, "backgroundColor")) {
            platform_view_set_bg_color(box, (uint32_t)bg);
        }
        apply_layout_params(box, view);
        /*
         * Pack + absolute align: only when a fill-parent group must place a
         * wrap-content child stack on the *main* axis (center/end).
         * Cross-axis-only gravity (e.g. center_horizontal on a column) must use
         * flex alone — a SIZE_CONTENT pack centered on screen clips long labels
         * to their middle.
         * Nested wrap_content groups never pack (align_child would expand them).
         */
        {
            int32_t lw = -2;
            int32_t lh = -2;
            int fill_parent;
            int axis_h = gravity & 0x07;
            int axis_v = gravity & 0x70;
            int main_axis_place = horizontal ? (axis_h == 0x01 || axis_h == 0x05)
                                            : (axis_v == 0x10 || axis_v == 0x50);

            layout_params_size(view, &lw, &lh);
            fill_parent = (lw == -1 && lh == -1);
            if (main_axis_place && fill_parent) {
                child_parent = platform_view_create_pack(box, horizontal);
            }
        }
        if (view_group_child_count(rt, view, &count) != 0) {
            return;
        }
        for (i = 0; i < count; i++) {
            sync_subtree(rt, child_parent, view_group_child_at(rt, view, i));
        }
        if (strcmp(class_desc, "Landroid/widget/FrameLayout;") == 0) {
            /* Position each child with layout_gravity (e.g. center in the blue banner). */
            frame_align_children(rt, box, view);
        } else {
            platform_view_set_gravity(box, gravity, horizontal);
            if (gravity != 0 && child_parent != box) {
                /* Pack is full width on a column, so cross-axis center lives here. */
                platform_view_set_gravity(child_parent, gravity, horizontal);
                platform_view_align_child(box, child_parent, gravity);
            }
        }
    }
}

void platform_sync_tree(Runtime *rt, PlatformView parent, JavaObject *root)
{
    sync_subtree(rt, parent, root);
}

void platform_sync_view_display(JavaObject *view)
{
    PlatformView widget;
    char *utf8;
    JValue stored;

    widget = platform_view_for(view);
    if (widget == NULL || !java_object_check(view)) {
        return;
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
}
