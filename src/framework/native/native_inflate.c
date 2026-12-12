#include "native_activity_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int descriptor_for_element(const char *element, char *out, size_t cap)
{
    size_t i;

    if (element == NULL || element[0] == '\0' || cap < 4) {
        return -1;
    }
    if (strchr(element, '.') != NULL) {
        if (strlen(element) + 3 > cap) {
            return -1;
        }
        out[0] = 'L';
        for (i = 0; element[i] != '\0'; i++) {
            out[i + 1] = element[i] == '.' ? '/' : element[i];
        }
        out[i + 1] = ';';
        out[i + 2] = '\0';
        return 0;
    }
    if (strcmp(element, "View") == 0 || strcmp(element, "ViewGroup") == 0 ||
        strcmp(element, "SurfaceView") == 0) {
        snprintf(out, cap, "Landroid/view/%s;", element);
        return 0;
    }
    if (strcmp(element, "Button") == 0 || strcmp(element, "TextView") == 0 ||
        strcmp(element, "EditText") == 0 || strcmp(element, "ImageView") == 0 ||
        strcmp(element, "LinearLayout") == 0 || strcmp(element, "FrameLayout") == 0 ||
        strcmp(element, "RelativeLayout") == 0) {
        snprintf(out, cap, "Landroid/widget/%s;", element);
        return 0;
    }
    snprintf(out, cap, "Landroid/view/ViewGroup;");
    return 0;
}

static int set_int_field(JavaObject *object, const char *name, int32_t value)
{
    JValue link;

    memset(&link, 0, sizeof(link));
    link.i = value;
    return java_object_set_field(object, NULL, name, link);
}

static int set_float_field(JavaObject *object, const char *name, float value)
{
    JValue link;

    memset(&link, 0, sizeof(link));
    link.f = value;
    return java_object_set_field(object, NULL, name, link);
}

static int set_linear_orientation(JavaObject *object, int horizontal)
{
    const char *class_desc = java_object_class(object);

    if (class_desc == NULL || strcmp(class_desc, "Landroid/widget/LinearLayout;") != 0) {
        return 0;
    }
    /* XmlView.horizontal mirrors android:orientation==horizontal; LinearLayout uses 0/1. */
    return set_int_field(object, "mOrientation", horizontal ? 0 : 1);
}

static int apply_view_attrs(Runtime *rt, JavaObject *object, const XmlView *node)
{
    (void)rt;
    if (node->has_gravity) {
        const char *class_desc = java_object_class(object);
        if (class_desc != NULL && strcmp(class_desc, "Landroid/widget/LinearLayout;") == 0) {
            if (set_int_field(object, "mGravity", node->gravity) != 0) {
                return -1;
            }
        } else if (set_int_field(object, "gravity", node->gravity) != 0) {
            return -1;
        }
    }
    if (set_int_field(object, "mPaddingLeft", node->padding_left) != 0 ||
        set_int_field(object, "mPaddingTop", node->padding_top) != 0 ||
        set_int_field(object, "mPaddingRight", node->padding_right) != 0 ||
        set_int_field(object, "mPaddingBottom", node->padding_bottom) != 0) {
        return -1;
    }
    if (node->has_background && set_int_field(object, "backgroundColor", (int32_t)node->background) != 0) {
        return -1;
    }
    if (node->has_text_color && set_int_field(object, "textColor", node->text_color) != 0) {
        return -1;
    }
    if (node->has_text_size && set_float_field(object, "textSize", node->text_size) != 0) {
        return -1;
    }
    return 0;
}

static int apply_layout_params(Runtime *rt, JavaObject *object, const XmlView *node)
{
    JavaObject *params;
    JValue link;
    const char *params_class = node->has_weight ? "Landroid/widget/LinearLayout$LayoutParams;"
                                                : "Landroid/view/ViewGroup$MarginLayoutParams;";

    params = java_object_new(rt, params_class);
    if (params == NULL) {
        params = java_object_new(rt, "Landroid/view/ViewGroup$MarginLayoutParams;");
    }
    if (params == NULL) {
        params = java_object_new(rt, "Landroid/view/ViewGroup$LayoutParams;");
    }
    if (params == NULL) {
        return -1;
    }
    if (set_int_field(params, "width", node->layout_width) != 0 ||
        set_int_field(params, "height", node->layout_height) != 0 ||
        set_int_field(params, "leftMargin", node->margin_left) != 0 ||
        set_int_field(params, "topMargin", node->margin_top) != 0 ||
        set_int_field(params, "rightMargin", node->margin_right) != 0 ||
        set_int_field(params, "bottomMargin", node->margin_bottom) != 0) {
        return -1;
    }
    if (node->has_weight) {
        set_float_field(params, "weight", node->weight);
    }
    memset(&link, 0, sizeof(link));
    link.l = params;
    return java_object_set_field(object, "Landroid/view/View;", "mLayoutParams", link);
}

static int views_from_xml(Runtime *rt, const XmlView *node, JavaObject *parent)
{
    for (; node != NULL; node = node->next) {
        JavaObject *object;

        if (node->kind == XML_VIEW_BUTTON || node->kind == XML_VIEW_TEXT) {
            const char *class_desc = node->kind == XML_VIEW_BUTTON ? "Landroid/widget/Button;"
                                                                   : "Landroid/widget/TextView;";
            object = java_object_new(rt, class_desc);
            if (object == NULL) {
                return -1;
            }
            if (native_views_set_text(rt, object, node->text) != 0 ||
                native_views_set_id(object, node->id) != 0 ||
                apply_view_attrs(rt, object, node) != 0 ||
                apply_layout_params(rt, object, node) != 0) {
                return -1;
            }
            native_views_remember(object);
        } else {
            char class_desc[256];

            if (descriptor_for_element(node->name, class_desc, sizeof(class_desc)) != 0) {
                return -1;
            }
            object = java_object_new(rt, class_desc);
            if (object == NULL) {
                return -1;
            }
            if (native_views_set_id(object, node->id) != 0 ||
                set_linear_orientation(object, node->horizontal) != 0 ||
                apply_view_attrs(rt, object, node) != 0 ||
                apply_layout_params(rt, object, node) != 0) {
                return -1;
            }
            if (node->id != 0) {
                native_views_remember(object);
            }
            if (views_from_xml(rt, node->child, object) != 0) {
                return -1;
            }
        }
        if (parent != NULL && view_group_add_child(rt, parent, object) != 0) {
            return -1;
        }
    }
    return 0;
}

int native_inflate_xml_root(Runtime *rt, const XmlView *root, JavaObject **out)
{
    JavaObject *view;
    char class_desc[256];

    if (rt == NULL || root == NULL || out == NULL) {
        return -1;
    }
    if (descriptor_for_element(root->name, class_desc, sizeof(class_desc)) != 0) {
        return -1;
    }
    view = java_object_new(rt, class_desc);
    if (view == NULL) {
        return -1;
    }
    if (native_views_set_id(view, root->id) != 0 ||
        set_linear_orientation(view, root->horizontal) != 0 ||
        apply_view_attrs(rt, view, root) != 0 || apply_layout_params(rt, view, root) != 0) {
        return -1;
    }
    if (root->id != 0) {
        native_views_remember(view);
    }
    if (views_from_xml(rt, root->child, view) != 0) {
        return -1;
    }
    *out = view;
    return 0;
}

static int native_layout_inflate(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    uint32_t id;
    const char *path;
    char fallback[64];
    const char *entry;
    uint8_t *xml = NULL;
    size_t xml_size = 0;
    XmlView *root = NULL;
    JavaObject *view;
    JavaObject *parent;
    JavaObject *attached = NULL;
    int attach;

    if (argc < 4 || result == NULL || native_activity_apk() == NULL) {
        return -1;
    }
    id = (uint32_t)args[1].i;
    parent = args[2].l;
    attach = args[3].i != 0;
    path = runtime_resource_string(rt, id);
    fprintf(stderr, "LayoutInflater.inflate %#x %s attach=%d\n", id, path != NULL ? path : "",
            attach);
    if (path != NULL && strncmp(path, "res/", 4) == 0) {
        entry = path;
    } else {
        snprintf(fallback, sizeof(fallback), "res/layout/activity_hello_jni.xml");
        entry = fallback;
    }
    if (apk_read_entry(native_activity_apk(), entry, &xml, &xml_size) != 0 ||
        binary_xml_views(xml, xml_size, &root) != 0) {
        fprintf(stderr, "failed to inflate %s\n", entry);
        free(xml);
        return -1;
    }
    free(xml);
    if (native_inflate_xml_root(rt, root, &view) != 0) {
        xml_view_free(root);
        return -1;
    }
    xml_view_free(root);
    if (view_group_attach(rt, parent, view, attach, &attached) != 0) {
        return -1;
    }
    result->l = attached;
    fprintf(stderr, "LayoutInflater.inflate view %p\n", (void *)result->l);
    return 0;
}

static int child_count(Runtime *rt, JavaObject *parent, int32_t *out)
{
    ArtMethod *method;
    JValue args[1];
    JValue result;

    if (out == NULL || !java_object_check(parent)) {
        return -1;
    }
    method = runtime_resolve_virtual(rt, java_object_class(parent), "getChildCount", "()I");
    if (method == NULL) {
        return -1;
    }
    memset(args, 0, sizeof(args));
    memset(&result, 0, sizeof(result));
    args[0].l = parent;
    if (runtime_invoke(rt, method, args, &result) != 0) {
        return -1;
    }
    *out = result.i;
    return 0;
}

static JavaObject *child_at(Runtime *rt, JavaObject *parent, int32_t index)
{
    ArtMethod *method;
    JValue args[2];
    JValue result;

    if (!java_object_check(parent) || index < 0) {
        return NULL;
    }
    method = runtime_resolve_virtual(rt, java_object_class(parent), "getChildAt",
                                     "(I)Landroid/view/View;");
    if (method == NULL) {
        return NULL;
    }
    memset(args, 0, sizeof(args));
    memset(&result, 0, sizeof(result));
    args[0].l = parent;
    args[1].i = index;
    if (runtime_invoke(rt, method, args, &result) != 0) {
        return NULL;
    }
    return result.l;
}

static JavaObject *find_in_tree(Runtime *rt, JavaObject *view, uint32_t id)
{
    int32_t count;
    int32_t i;

    if (!java_object_check(view)) {
        return NULL;
    }
    if (native_views_has_id(view, id)) {
        return view;
    }
    if (child_count(rt, view, &count) != 0) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        JavaObject *found = find_in_tree(rt, child_at(rt, view, i), id);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static int native_view_find_view_by_id(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    result->l = find_in_tree(rt, args[0].l, (uint32_t)args[1].i);
    return 0;
}

int native_register_inflate(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Landroid/view/LayoutInflater;", "inflate", "(ILandroid/view/ViewGroup;Z)Landroid/view/View;",
         native_layout_inflate},
        {"Landroid/view/View;", "findViewById", "(I)Landroid/view/View;", native_view_find_view_by_id},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
