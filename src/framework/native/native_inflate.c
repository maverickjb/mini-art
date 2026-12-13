#include "native_activity_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Inflate bridge — TEMPORARY. Ownership: docs/inflate-boundary.md
 *
 * Today: C walks XmlView, calls LayoutInflater.createView + applyParsedAttrs.
 * Target (AOSP): Java LayoutInflater.createViewFromTag / rInflate; C only
 * decodes binary XML into parser/AttributeSet-shaped attrs.
 *
 * DELETE TARGETS (do not grow): fill_parsed_attrs, create_and_bind,
 * views_from_xml, native_inflate_xml_root tree walk, ParsedAttrs fill.
 * STOP-ADDING: no new View logic here — thin or delete only.
 */

static int invoke_virtual(Runtime *rt, JavaObject *object, const char *name, const char *proto,
                          JValue *args, uint32_t argc, JValue *result)
{
    ArtMethod *method;

    (void)argc;
    if (!java_object_check(object)) {
        return -1;
    }
    method = runtime_resolve_virtual(rt, java_object_class(object), name, proto);
    if (method == NULL) {
        method = runtime_find_method(rt, java_object_class(object), name, proto);
    }
    if (method == NULL) {
        fprintf(stderr, "inflate missing %s%s on %s\n", name, proto, java_object_class(object));
        return -1;
    }
    return runtime_invoke(rt, method, args, result);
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

static int set_bool_field(JavaObject *object, const char *name, int value)
{
    JValue link;

    memset(&link, 0, sizeof(link));
    link.i = value != 0;
    return java_object_set_field(object, NULL, name, link);
}

/* DELETE TARGET: C→ParsedAttrs field poke; replaced by AttributeSet. */
static int fill_parsed_attrs(Runtime *rt, JavaObject *attrs, const XmlView *node)
{
    JValue link;

    if (set_int_field(attrs, "id", (int32_t)node->id) != 0 ||
        set_int_field(attrs, "paddingLeft", node->padding_left) != 0 ||
        set_int_field(attrs, "paddingTop", node->padding_top) != 0 ||
        set_int_field(attrs, "paddingRight", node->padding_right) != 0 ||
        set_int_field(attrs, "paddingBottom", node->padding_bottom) != 0 ||
        set_int_field(attrs, "layoutWidth", node->layout_width) != 0 ||
        set_int_field(attrs, "layoutHeight", node->layout_height) != 0 ||
        set_int_field(attrs, "marginLeft", node->margin_left) != 0 ||
        set_int_field(attrs, "marginTop", node->margin_top) != 0 ||
        set_int_field(attrs, "marginRight", node->margin_right) != 0 ||
        set_int_field(attrs, "marginBottom", node->margin_bottom) != 0) {
        return -1;
    }
    if (node->text != NULL) {
        JavaObject *text = native_new_string(rt, node->text);
        if (text == NULL) {
            return -1;
        }
        memset(&link, 0, sizeof(link));
        link.l = text;
        if (java_object_set_field(attrs, NULL, "text", link) != 0) {
            return -1;
        }
    }
    if (set_bool_field(attrs, "hasGravity", node->has_gravity) != 0 ||
        set_int_field(attrs, "gravity", node->gravity) != 0 ||
        set_bool_field(attrs, "hasTextColor", node->has_text_color) != 0 ||
        set_int_field(attrs, "textColor", node->text_color) != 0 ||
        set_bool_field(attrs, "hasTextSize", node->has_text_size) != 0 ||
        set_float_field(attrs, "textSize", node->text_size) != 0 ||
        set_bool_field(attrs, "hasBackground", node->has_background) != 0 ||
        set_int_field(attrs, "background", (int32_t)node->background) != 0 ||
        set_bool_field(attrs, "hasOrientation", 1) != 0 ||
        set_bool_field(attrs, "horizontal", node->horizontal) != 0 ||
        set_bool_field(attrs, "hasWeight", node->has_weight) != 0 ||
        set_float_field(attrs, "weight", node->weight) != 0) {
        return -1;
    }
    return 0;
}

/* DELETE TARGET: View construction belongs in Java createViewFromTag. */
static JavaObject *create_and_bind(Runtime *rt, JavaObject *inflater, const XmlView *node)
{
    JavaObject *name;
    JavaObject *attrs;
    JavaObject *view;
    JValue args[3];
    JValue result;

    if (node == NULL || node->name == NULL) {
        return NULL;
    }
    name = native_new_string(rt, node->name);
    if (name == NULL) {
        return NULL;
    }
    memset(args, 0, sizeof(args));
    memset(&result, 0, sizeof(result));
    args[0].l = inflater;
    args[1].l = name;
    args[2].l = NULL; /* Context; constructors accept null in mini-art. */
    if (invoke_virtual(rt, inflater, "createView",
                       "(Ljava/lang/String;Landroid/content/Context;)Landroid/view/View;", args, 3,
                       &result) != 0 ||
        !java_object_check(result.l)) {
        fprintf(stderr, "LayoutInflater.createView failed for %s\n", node->name);
        return NULL;
    }
    view = result.l;

    attrs = java_object_new(rt, "Landroid/view/LayoutInflater$ParsedAttrs;");
    if (attrs == NULL || fill_parsed_attrs(rt, attrs, node) != 0) {
        fprintf(stderr, "ParsedAttrs fill failed for %s\n", node->name);
        return NULL;
    }
    memset(args, 0, sizeof(args));
    args[0].l = inflater;
    args[1].l = view;
    args[2].l = attrs;
    if (invoke_virtual(rt, inflater, "applyParsedAttrs",
                       "(Landroid/view/View;Landroid/view/LayoutInflater$ParsedAttrs;)V", args, 3,
                       NULL) != 0) {
        fprintf(stderr, "LayoutInflater.applyParsedAttrs failed for %s\n", node->name);
        return NULL;
    }
    return view;
}

/* DELETE TARGET: tree recurse belongs in Java rInflate. */
static int views_from_xml(Runtime *rt, JavaObject *inflater, const XmlView *node,
                          JavaObject *parent)
{
    for (; node != NULL; node = node->next) {
        JavaObject *object = create_and_bind(rt, inflater, node);
        if (object == NULL) {
            return -1;
        }
        if (node->child != NULL && views_from_xml(rt, inflater, node->child, object) != 0) {
            return -1;
        }
        if (parent != NULL && view_group_add_child(rt, parent, object) != 0) {
            return -1;
        }
    }
    return 0;
}

static JavaObject *ensure_inflater(Runtime *rt)
{
    return java_object_new(rt, "Landroid/view/LayoutInflater;");
}

/* DELETE TARGET: entry that keeps tree walk in C; Java should own inflate. */
int native_inflate_xml_root(Runtime *rt, const XmlView *root, JavaObject **out)
{
    JavaObject *inflater;
    JavaObject *view;

    if (rt == NULL || root == NULL || out == NULL) {
        return -1;
    }
    inflater = ensure_inflater(rt);
    if (inflater == NULL) {
        return -1;
    }
    view = create_and_bind(rt, inflater, root);
    if (view == NULL) {
        return -1;
    }
    if (views_from_xml(rt, inflater, root->child, view) != 0) {
        return -1;
    }
    *out = view;
    return 0;
}

/* Bridge entry: open layout bytes + decode; tree build still via native_inflate_xml_root.
 * Target: thin native open → Java LayoutInflater.inflate(XmlPullParser, …). */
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

int native_register_inflate(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Landroid/view/LayoutInflater;", "inflate", "(ILandroid/view/ViewGroup;Z)Landroid/view/View;",
         native_layout_inflate},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
