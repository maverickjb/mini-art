#include "native_activity_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Inflate bridge — C decodes XmlView → InflateNode + XmlAttributeSet only.
 * Java LayoutInflater.inflateTree owns createViewFromTag / rInflate / View tree.
 * Ownership: docs/inflate-boundary.md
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

static int attrs_put_int(Runtime *rt, JavaObject *attrs, const char *name, int32_t value)
{
    JavaObject *key;
    JValue args[3];

    key = native_new_string(rt, name);
    if (key == NULL) {
        return -1;
    }
    memset(args, 0, sizeof(args));
    args[0].l = attrs;
    args[1].l = key;
    args[2].i = value;
    return invoke_virtual(rt, attrs, "putInt", "(Ljava/lang/String;I)V", args, 3, NULL);
}

static int attrs_put_float(Runtime *rt, JavaObject *attrs, const char *name, float value)
{
    JavaObject *key;
    JValue args[3];

    key = native_new_string(rt, name);
    if (key == NULL) {
        return -1;
    }
    memset(args, 0, sizeof(args));
    args[0].l = attrs;
    args[1].l = key;
    args[2].f = value;
    return invoke_virtual(rt, attrs, "putFloat", "(Ljava/lang/String;F)V", args, 3, NULL);
}

static int attrs_put_string(Runtime *rt, JavaObject *attrs, const char *name, const char *value)
{
    JavaObject *key;
    JavaObject *text;
    JValue args[3];

    if (value == NULL) {
        return 0;
    }
    key = native_new_string(rt, name);
    text = native_new_string(rt, value);
    if (key == NULL || text == NULL) {
        return -1;
    }
    memset(args, 0, sizeof(args));
    args[0].l = attrs;
    args[1].l = key;
    args[2].l = text;
    return invoke_virtual(rt, attrs, "putString", "(Ljava/lang/String;Ljava/lang/String;)V", args, 3,
                          NULL);
}

static int attrs_put_resource(Runtime *rt, JavaObject *attrs, const char *name, int32_t res_id)
{
    JavaObject *key;
    JValue args[3];

    key = native_new_string(rt, name);
    if (key == NULL) {
        return -1;
    }
    memset(args, 0, sizeof(args));
    args[0].l = attrs;
    args[1].l = key;
    args[2].i = res_id;
    return invoke_virtual(rt, attrs, "putResource", "(Ljava/lang/String;I)V", args, 3, NULL);
}

/* Res_value dimension → px at density 1 (bridge helper until TypedArray exists). */
static int32_t complex_to_px(uint32_t data)
{
    int32_t mantissa = ((int32_t)data) >> 8;
    int radix = (data >> 4) & 0x3;
    float value;

    switch (radix) {
    case 1:
        value = (float)mantissa / 128.0f;
        break;
    case 2:
        value = (float)mantissa / 32768.0f;
        break;
    case 3:
        value = (float)mantissa / 8388608.0f;
        break;
    default:
        value = (float)mantissa;
        break;
    }
    if (value > 0.0f && value < 1.0f) {
        return 1;
    }
    return (int32_t)value;
}

static float complex_to_float(uint32_t data)
{
    int32_t mantissa = ((int32_t)data) >> 8;
    int radix = (data >> 4) & 0x3;

    switch (radix) {
    case 1:
        return (float)mantissa / 128.0f;
    case 2:
        return (float)mantissa / 32768.0f;
    case 3:
        return (float)mantissa / 8388608.0f;
    default:
        return (float)mantissa;
    }
}

static int32_t layout_size_value(uint8_t value_type, uint32_t data)
{
    if (value_type == 0x10) {
        return (int32_t)data;
    }
    if (value_type == 0x05) {
        return complex_to_px(data);
    }
    return -2;
}

static int is_color_type(uint8_t value_type)
{
    return value_type == 0x1c || value_type == 0x1d || value_type == 0x1e || value_type == 0x1f;
}

/*
 * Map decoded Res_value attrs into XmlAttributeSet (local names).
 * Dimension/float coercion stays here until Resources.Theme/TypedArray exists.
 */
static int fill_attribute_set(Runtime *rt, JavaObject *attrs, const XmlView *node)
{
    size_t i;

    for (i = 0; i < node->attr_count; i++) {
        const XmlAttr *attr = &node->attrs[i];
        const char *name = attr->name;
        uint8_t type = attr->value_type;
        uint32_t data = attr->data;

        if (name == NULL) {
            continue;
        }
        if (type == 0x01) {
            uint8_t resolved_type = 0;
            uint32_t resolved_data = 0;

            /*
             * android:id="@+id/foo" — the reference data is the view id. Resolving
             * the id resource yields a boolean false (0) and would wipe setId.
             */
            if (strcmp(name, "id") == 0) {
                if (attrs_put_resource(rt, attrs, name, (int32_t)data) != 0) {
                    return -1;
                }
                continue;
            }
            /*
             * @color/@dimen/@string references: resolve once into AttributeSet so
             * LayoutInflater can apply concrete ints (padding must not be a res id).
             */
            if (runtime_resource_value(rt, data, &resolved_type, &resolved_data) == 0) {
                if (resolved_type == 0x03) {
                    const char *text = runtime_resource_string(rt, data);
                    if (attrs_put_string(rt, attrs, name, text != NULL ? text : "") != 0) {
                        return -1;
                    }
                } else if (resolved_type == 0x05) {
                    if (strcmp(name, "textSize") == 0) {
                        if (attrs_put_float(rt, attrs, name, complex_to_float(resolved_data)) !=
                            0) {
                            return -1;
                        }
                    } else if (attrs_put_int(rt, attrs, name, complex_to_px(resolved_data)) != 0) {
                        return -1;
                    }
                } else if (is_color_type(resolved_type)) {
                    if (attrs_put_int(rt, attrs, name, (int32_t)resolved_data) != 0) {
                        return -1;
                    }
                } else if (resolved_type == 0x10 || resolved_type == 0x11 ||
                           resolved_type == 0x12) {
                    if (attrs_put_int(rt, attrs, name, (int32_t)resolved_data) != 0) {
                        return -1;
                    }
                } else if (attrs_put_resource(rt, attrs, name, (int32_t)data) != 0) {
                    return -1;
                }
            } else if (attrs_put_resource(rt, attrs, name, (int32_t)data) != 0) {
                return -1;
            }
        } else if (type == 0x03) {
            const char *text = attr->string_value != NULL ? attr->string_value : "";
            if (attrs_put_string(rt, attrs, name, text) != 0) {
                return -1;
            }
        } else if (type == 0x04) {
            union {
                uint32_t u;
                float f;
            } bits;
            bits.u = data;
            if (attrs_put_float(rt, attrs, name, bits.f) != 0) {
                return -1;
            }
        } else if (type == 0x05) {
            if (strcmp(name, "textSize") == 0) {
                if (attrs_put_float(rt, attrs, name, complex_to_float(data)) != 0) {
                    return -1;
                }
            } else if (strcmp(name, "layout_width") == 0 || strcmp(name, "layout_height") == 0) {
                if (attrs_put_int(rt, attrs, name, layout_size_value(type, data)) != 0) {
                    return -1;
                }
            } else if (attrs_put_int(rt, attrs, name, complex_to_px(data)) != 0) {
                return -1;
            }
        } else if (type == 0x10 || type == 0x11 || type == 0x12) {
            /* 0x12 = TYPE_INT_BOOLEAN (e.g. textAllCaps=true → 0xffffffff). */
            if (strcmp(name, "layout_width") == 0 || strcmp(name, "layout_height") == 0) {
                if (attrs_put_int(rt, attrs, name, layout_size_value(type, data)) != 0) {
                    return -1;
                }
            } else if (attrs_put_int(rt, attrs, name, (int32_t)data) != 0) {
                return -1;
            }
        } else if (is_color_type(type)) {
            if (attrs_put_int(rt, attrs, name, (int32_t)data) != 0) {
                return -1;
            }
        }
    }
    return 0;
}

static int set_object_field(JavaObject *object, const char *name, JavaObject *value)
{
    JValue link;

    memset(&link, 0, sizeof(link));
    link.l = value;
    return java_object_set_field(object, NULL, name, link);
}

/* java_object_new does not run <init>; field array initializers need it. */
static int invoke_default_init(Runtime *rt, JavaObject *object)
{
    ArtMethod *method;
    JValue args[1];

    if (!java_object_check(object)) {
        return -1;
    }
    method = runtime_find_method(rt, java_object_class(object), "<init>", "()V");
    if (method == NULL) {
        return -1;
    }
    memset(args, 0, sizeof(args));
    args[0].l = object;
    return runtime_invoke(rt, method, args, NULL);
}

static JavaObject *new_initialized(Runtime *rt, const char *class_desc)
{
    JavaObject *object = java_object_new(rt, class_desc);

    if (object == NULL || invoke_default_init(rt, object) != 0) {
        return NULL;
    }
    return object;
}

/* Decode tree only — no View construction. */
static JavaObject *inflate_node_from_xml(Runtime *rt, const XmlView *xml)
{
    JavaObject *node;
    JavaObject *attrs;
    JavaObject *name;
    JavaObject *first_child = NULL;
    JavaObject *prev_sibling = NULL;
    const XmlView *child;

    if (xml == NULL || xml->name == NULL) {
        return NULL;
    }
    node = new_initialized(rt, "Landroid/view/LayoutInflater$InflateNode;");
    attrs = new_initialized(rt, "Landroid/util/XmlAttributeSet;");
    name = native_new_string(rt, xml->name);
    if (node == NULL || attrs == NULL || name == NULL) {
        return NULL;
    }
    if (set_object_field(node, "name", name) != 0 || set_object_field(node, "attrs", attrs) != 0) {
        return NULL;
    }
    if (fill_attribute_set(rt, attrs, xml) != 0) {
        fprintf(stderr, "AttributeSet fill failed for %s\n", xml->name);
        return NULL;
    }
    for (child = xml->child; child != NULL; child = child->next) {
        JavaObject *child_node = inflate_node_from_xml(rt, child);
        if (child_node == NULL) {
            return NULL;
        }
        if (first_child == NULL) {
            first_child = child_node;
            if (set_object_field(node, "firstChild", first_child) != 0) {
                return NULL;
            }
        } else if (set_object_field(prev_sibling, "next", child_node) != 0) {
            return NULL;
        }
        prev_sibling = child_node;
    }
    return node;
}

static JavaObject *ensure_inflater(Runtime *rt)
{
    return new_initialized(rt, "Landroid/view/LayoutInflater;");
}

int native_inflate_xml_root(Runtime *rt, const XmlView *root, JavaObject **out)
{
    JavaObject *inflater;
    JavaObject *node;
    JValue args[2];
    JValue result;

    if (rt == NULL || root == NULL || out == NULL) {
        return -1;
    }
    inflater = ensure_inflater(rt);
    if (inflater == NULL) {
        return -1;
    }
    node = inflate_node_from_xml(rt, root);
    if (node == NULL) {
        fprintf(stderr, "failed to build InflateNode tree\n");
        return -1;
    }
    memset(args, 0, sizeof(args));
    memset(&result, 0, sizeof(result));
    args[0].l = inflater;
    args[1].l = node;
    if (invoke_virtual(rt, inflater, "inflateTree",
                       "(Landroid/view/LayoutInflater$InflateNode;)Landroid/view/View;", args, 2,
                       &result) != 0 ||
        !java_object_check(result.l)) {
        fprintf(stderr, "LayoutInflater.inflateTree failed\n");
        return -1;
    }
    *out = result.l;
    return 0;
}

/* Open layout bytes + decode; View tree built in Java inflateTree. */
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
