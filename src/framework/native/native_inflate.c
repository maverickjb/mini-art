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

/* Raw TYPE_DIMENSION complex word — Java TypedArray coerces to px. */
static int attrs_put_dimension(Runtime *rt, JavaObject *attrs, const char *name, int32_t complex)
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
    args[2].i = complex;
    return invoke_virtual(rt, attrs, "putDimension", "(Ljava/lang/String;I)V", args, 3, NULL);
}

static int attrs_set_id(Runtime *rt, JavaObject *attrs, const char *name, uint32_t attr_id)
{
    JavaObject *key;
    JValue args[3];

    if (name == NULL || attr_id == 0) {
        return 0;
    }
    key = native_new_string(rt, name);
    if (key == NULL) {
        return -1;
    }
    memset(args, 0, sizeof(args));
    args[0].l = attrs;
    args[1].l = key;
    args[2].i = (int32_t)attr_id;
    return invoke_virtual(rt, attrs, "setAttributeResourceId", "(Ljava/lang/String;I)V", args, 3,
                          NULL);
}

static int attrs_has(Runtime *rt, JavaObject *attrs, const char *name)
{
    JavaObject *key;
    JValue args[2];
    JValue result;

    key = native_new_string(rt, name);
    if (key == NULL) {
        return 0;
    }
    memset(args, 0, sizeof(args));
    memset(&result, 0, sizeof(result));
    args[0].l = attrs;
    args[1].l = key;
    if (invoke_virtual(rt, attrs, "hasAttribute", "(Ljava/lang/String;)Z", args, 2, &result) !=
        0) {
        return 0;
    }
    return result.i != 0;
}

/* Framework android.R.attr ids used by app-debug styles → AttributeSet local names. */
static const char *android_attr_name(uint32_t attr_id)
{
    switch (attr_id) {
    case 0x01010034:
        return "textAppearance";
    case 0x01010095:
        return "textSize";
    case 0x01010097:
        return "textStyle";
    case 0x01010098:
        return "textColor";
    case 0x010100af:
        return "gravity";
    case 0x010100d4:
        return "background";
    case 0x010100d5:
        return "padding";
    case 0x010100d6:
        return "paddingLeft";
    case 0x010100d7:
        return "paddingTop";
    case 0x010100d8:
        return "paddingRight";
    case 0x010100d9:
        return "paddingBottom";
    case 0x0101013f:
        return "minWidth";
    case 0x01010140:
        return "minHeight";
    case 0x01010153:
        return "maxLines";
    case 0x0101038c:
        return "textAllCaps";
    case 0x010103ac:
        return "fontFamily";
    default:
        return NULL;
    }
}

/*
 * layout_width/height still need concrete ints for LayoutParams (match_parent /
 * wrap_content / px). Padding/margins/textSize stay typed for Java TypedArray.
 */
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
 * Put one Res_value into XmlAttributeSet (local name).
 * @dimen / TYPE_DIMENSION stay typed for Java TypedArray; @string/@color still
 * resolve here so text/colors remain concrete AttributeSet values.
 */
static int put_attr_value(Runtime *rt, JavaObject *attrs, const char *name, uint8_t type,
                          uint32_t data, const char *string_value)
{
    if (name == NULL) {
        return 0;
    }
    if (type == 0x01) {
        uint8_t resolved_type = 0;
        uint32_t resolved_data = 0;

        /*
         * android:id="@+id/foo" — the reference data is the view id. Resolving
         * the id resource yields a boolean false (0) and would wipe setId.
         */
        if (strcmp(name, "id") == 0 || strcmp(name, "style") == 0 ||
            strcmp(name, "layout") == 0) {
            return attrs_put_resource(rt, attrs, name, (int32_t)data);
        }
        if (runtime_resource_value(rt, data, &resolved_type, &resolved_data) == 0) {
            if (resolved_type == 0x03) {
                const char *text = runtime_resource_string(rt, data);
                return attrs_put_string(rt, attrs, name, text != NULL ? text : "");
            }
            /* @dimen — keep resource id; TypedArray.getDimension* resolves. */
            if (resolved_type == 0x05) {
                if (strcmp(name, "layout_width") == 0 || strcmp(name, "layout_height") == 0) {
                    return attrs_put_int(rt, attrs, name, complex_to_px(resolved_data));
                }
                return attrs_put_resource(rt, attrs, name, (int32_t)data);
            }
            if (is_color_type(resolved_type)) {
                return attrs_put_int(rt, attrs, name, (int32_t)resolved_data);
            }
            if (resolved_type == 0x10 || resolved_type == 0x11 || resolved_type == 0x12) {
                return attrs_put_int(rt, attrs, name, (int32_t)resolved_data);
            }
        }
        return attrs_put_resource(rt, attrs, name, (int32_t)data);
    }
    if (type == 0x02) {
        JavaObject *key;
        JValue args[3];

        key = native_new_string(rt, name);
        if (key == NULL) {
            return -1;
        }
        memset(args, 0, sizeof(args));
        args[0].l = attrs;
        args[1].l = key;
        args[2].i = (int32_t)data;
        return invoke_virtual(rt, attrs, "putAttribute", "(Ljava/lang/String;I)V", args, 3, NULL);
    }
    if (type == 0x03) {
        const char *text = string_value != NULL ? string_value : "";
        return attrs_put_string(rt, attrs, name, text);
    }
    if (type == 0x04) {
        union {
            uint32_t u;
            float f;
        } bits;
        bits.u = data;
        return attrs_put_float(rt, attrs, name, bits.f);
    }
    if (type == 0x05) {
        if (strcmp(name, "layout_width") == 0 || strcmp(name, "layout_height") == 0) {
            return attrs_put_int(rt, attrs, name, layout_size_value(type, data));
        }
        return attrs_put_dimension(rt, attrs, name, (int32_t)data);
    }
    if (type == 0x10 || type == 0x11 || type == 0x12) {
        /* 0x12 = TYPE_INT_BOOLEAN (e.g. textAllCaps=true → 0xffffffff). */
        if (strcmp(name, "layout_width") == 0 || strcmp(name, "layout_height") == 0) {
            return attrs_put_int(rt, attrs, name, layout_size_value(type, data));
        }
        return attrs_put_int(rt, attrs, name, (int32_t)data);
    }
    if (is_color_type(type)) {
        return attrs_put_int(rt, attrs, name, (int32_t)data);
    }
    return 0;
}

/*
 * Flatten style= bag into AttributeSet. Parent styles first; skip names already set
 * (XML wins over style; child style wins over parent).
 */
static int merge_style(Runtime *rt, JavaObject *attrs, uint32_t style_id, int depth)
{
    uint32_t parent = 0;
    const ResourceStyleEntry *entries = NULL;
    size_t count = 0;
    size_t i;

    if (style_id == 0 || depth > 32) {
        return 0;
    }
    if (runtime_resource_style(rt, style_id, &parent, &entries, &count) != 0) {
        return 0;
    }
    if (parent != 0 && merge_style(rt, attrs, parent, depth + 1) != 0) {
        return -1;
    }
    for (i = 0; i < count; i++) {
        const char *name = android_attr_name(entries[i].attr_id);
        if (name == NULL) {
            continue;
        }
        if (attrs_has(rt, attrs, name)) {
            continue;
        }
        if (put_attr_value(rt, attrs, name, entries[i].value_type, entries[i].data, NULL) != 0) {
            return -1;
        }
        if (attrs_set_id(rt, attrs, name, entries[i].attr_id) != 0) {
            return -1;
        }
    }
    return 0;
}

/*
 * Map decoded Res_value attrs into XmlAttributeSet (local names), then merge style=.
 * Dimensions stay TYPE_DIMENSION / TYPE_RESOURCE for Java TypedArray.
 */
static int fill_attribute_set(Runtime *rt, JavaObject *attrs, const XmlView *node)
{
    size_t i;
    uint32_t style_id = 0;

    for (i = 0; i < node->attr_count; i++) {
        const XmlAttr *attr = &node->attrs[i];
        if (attr->name != NULL && strcmp(attr->name, "style") == 0 && attr->value_type == 0x01) {
            style_id = attr->data;
        }
        if (put_attr_value(rt, attrs, attr->name, attr->value_type, attr->data,
                           attr->string_value) != 0) {
            return -1;
        }
        if (attrs_set_id(rt, attrs, attr->name, attr->attr_id) != 0) {
            return -1;
        }
    }
    if (style_id != 0 && merge_style(rt, attrs, style_id, 0) != 0) {
        return -1;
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

/* Dot class name → L…; descriptor (androidx.foo.Bar → Landroidx/foo/Bar;). */
static int class_name_to_descriptor(const char *name, char *out, size_t out_size)
{
    size_t i;
    size_t n;

    if (name == NULL || out == NULL || out_size < 4) {
        return -1;
    }
    n = strlen(name);
    if (n + 3 > out_size) {
        return -1;
    }
    out[0] = 'L';
    for (i = 0; i < n; i++) {
        out[1 + i] = name[i] == '.' ? '/' : name[i];
    }
    out[1 + n] = ';';
    out[2 + n] = '\0';
    return 0;
}

/*
 * Class-name inflate for FQCN / androidx.* — load from APK or framework DEX,
 * then (Context, AttributeSet) or (Context) constructor.
 */
static int native_create_view_from_class(Runtime *rt, const JValue *args, uint32_t argc,
                                         JValue *result)
{
    char *class_name = NULL;
    char descriptor[256];
    JavaObject *object;
    JavaObject *context;
    JavaObject *attrs;
    ArtMethod *init;
    JValue invoke_args[3];
    JValue invoke_result;
    int with_attrs;

    if (argc < 4 || result == NULL || !java_object_check(args[0].l) ||
        !java_object_check(args[1].l)) {
        return -1;
    }
    class_name = java_string_utf8(args[1].l);
    context = args[2].l;
    attrs = args[3].l;
    if (class_name == NULL || class_name_to_descriptor(class_name, descriptor, sizeof(descriptor)) !=
                                  0) {
        free(class_name);
        return -1;
    }
    fprintf(stderr, "LayoutInflater.createViewFromClass %s -> %s\n", class_name, descriptor);
    free(class_name);
    if (runtime_initialize_class(rt, descriptor) != 0) {
        fprintf(stderr, "createViewFromClass: class init failed %s\n", descriptor);
        return -1;
    }
    object = java_object_new(rt, descriptor);
    if (object == NULL) {
        fprintf(stderr, "createViewFromClass: alloc failed %s\n", descriptor);
        return -1;
    }
    with_attrs = java_object_check(attrs);
    init = NULL;
    if (with_attrs) {
        init = runtime_find_method(rt, descriptor, "<init>",
                                   "(Landroid/content/Context;Landroid/util/AttributeSet;)V");
    }
    if (init == NULL) {
        init = runtime_find_method(rt, descriptor, "<init>", "(Landroid/content/Context;)V");
        with_attrs = 0;
    }
    if (init == NULL) {
        fprintf(stderr, "createViewFromClass: no Context ctor on %s\n", descriptor);
        return -1;
    }
    memset(invoke_args, 0, sizeof(invoke_args));
    memset(&invoke_result, 0, sizeof(invoke_result));
    invoke_args[0].l = object;
    invoke_args[1].l = context;
    if (with_attrs) {
        invoke_args[2].l = attrs;
    }
    if (runtime_invoke(rt, init, invoke_args, &invoke_result) != 0) {
        fprintf(stderr, "createViewFromClass: <init> failed %s\n", descriptor);
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->l = object;
    return 0;
}

int native_inflate_xml_root_with_inflater(Runtime *rt, const XmlView *root, JavaObject *inflater,
                                          JavaObject **out)
{
    JavaObject *node;
    JValue args[2];
    JValue result;

    if (rt == NULL || root == NULL || out == NULL) {
        return -1;
    }
    if (!java_object_check(inflater)) {
        inflater = ensure_inflater(rt);
    }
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

int native_inflate_xml_root(Runtime *rt, const XmlView *root, JavaObject **out)
{
    return native_inflate_xml_root_with_inflater(rt, root, NULL, out);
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
    /* args[0] is this LayoutInflater — keep Factory2 / mContext. */
    if (native_inflate_xml_root_with_inflater(rt, root, args[0].l, &view) != 0) {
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

/* Decode compiled drawable XML into an InflateNode tree. Java owns inflation. */
static int native_resources_decode_xml(Runtime *rt, const JValue *args, uint32_t argc,
                                       JValue *result)
{
    uint32_t id;
    const char *path;
    uint8_t *xml = NULL;
    size_t xml_size = 0;
    XmlView *root = NULL;
    JavaObject *node;

    if (argc < 2 || result == NULL || native_activity_apk() == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    id = (uint32_t)args[1].i;
    path = runtime_resource_string(rt, id);
    if (path == NULL || strncmp(path, "res/", 4) != 0) {
        fprintf(stderr, "Resources.decodeXml %#x missing path\n", id);
        return 0;
    }
    if (apk_read_entry(native_activity_apk(), path, &xml, &xml_size) != 0 ||
        binary_xml_views(xml, xml_size, &root) != 0) {
        fprintf(stderr, "Resources.decodeXml failed %s\n", path);
        free(xml);
        return 0;
    }
    free(xml);
    node = inflate_node_from_xml(rt, root);
    xml_view_free(root);
    if (node == NULL) {
        fprintf(stderr, "Resources.decodeXml tree failed %s\n", path);
        return 0;
    }
    fprintf(stderr, "Resources.decodeXml %#x %s\n", id, path);
    result->l = node;
    return 0;
}

int native_register_inflate(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Landroid/view/LayoutInflater;", "inflate", "(ILandroid/view/ViewGroup;Z)Landroid/view/View;",
         native_layout_inflate},
        {"Landroid/view/LayoutInflater;", "createViewFromClass",
         "(Ljava/lang/String;Landroid/content/Context;Landroid/util/AttributeSet;)Landroid/view/View;",
         native_create_view_from_class},
        {"Landroid/content/res/Resources;", "decodeXml",
         "(I)Landroid/view/LayoutInflater$InflateNode;", native_resources_decode_xml},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
