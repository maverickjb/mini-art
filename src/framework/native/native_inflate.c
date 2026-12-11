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

static int set_constraint(JavaObject *object, const char *name, uint32_t id)
{
    JValue link;

    if (id == 0) {
        return 0;
    }
    memset(&link, 0, sizeof(link));
    link.i = (int32_t)id;
    return java_object_set_field(object, NULL, name, link);
}

static int views_from_xml(Runtime *rt, const XmlView *node, JavaObject **out)
{
    JavaObject *first = NULL;
    JavaObject *previous = NULL;

    if (out == NULL) {
        return -1;
    }
    *out = NULL;
    for (; node != NULL; node = node->next) {
        JavaObject *object;
        JValue link;

        if (node->kind == XML_VIEW_BUTTON || node->kind == XML_VIEW_TEXT) {
            const char *class_desc = node->kind == XML_VIEW_BUTTON ? "Landroid/widget/Button;"
                                                                   : "Landroid/widget/TextView;";
            object = java_object_new(rt, class_desc);
            if (object == NULL) {
                return -1;
            }
            if (native_views_set_text(rt, object, node->text) != 0 ||
                native_views_set_id(object, node->id) != 0 ||
                set_constraint(object, "constraintTop", node->constraint_top) != 0 ||
                set_constraint(object, "constraintBottom", node->constraint_bottom) != 0 ||
                set_constraint(object, "constraintLeft", node->constraint_left) != 0 ||
                set_constraint(object, "constraintRight", node->constraint_right) != 0) {
                return -1;
            }
            native_views_remember(object);
        } else {
            JavaObject *child = NULL;
            if (views_from_xml(rt, node->child, &child) != 0) {
                return -1;
            }
            char class_desc[256];

            if (descriptor_for_element(node->name, class_desc, sizeof(class_desc)) != 0) {
                return -1;
            }
            object = java_object_new(rt, class_desc);
            if (object == NULL) {
                return -1;
            }
            if (native_views_set_id(object, node->id) != 0) {
                return -1;
            }
            memset(&link, 0, sizeof(link));
            link.i = node->horizontal;
            if (java_object_set_field(object, NULL, "horizontal", link) != 0) {
                return -1;
            }
            memset(&link, 0, sizeof(link));
            link.l = child;
            if (java_object_set_field(object, NULL, "child", link) != 0) {
                return -1;
            }
        }
        if (first == NULL) {
            first = object;
        }
        if (previous != NULL) {
            memset(&link, 0, sizeof(link));
            link.l = object;
            if (java_object_set_field(previous, NULL, "next", link) != 0) {
                return -1;
            }
        }
        previous = object;
    }
    *out = first;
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
    JavaObject *children = NULL;
    JavaObject *parent;
    JavaObject *attached = NULL;
    int attach;
    JValue link;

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
    {
        char class_desc[256];

        if (descriptor_for_element(root->name, class_desc, sizeof(class_desc)) != 0) {
            xml_view_free(root);
            return -1;
        }
        view = java_object_new(rt, class_desc);
    }
    if (view == NULL) {
        xml_view_free(root);
        return -1;
    }
    if (native_views_set_id(view, root->id) != 0) {
        xml_view_free(root);
        return -1;
    }
    if (root->id != 0) {
        native_views_remember(view);
    }
    memset(&link, 0, sizeof(link));
    link.i = root->horizontal;
    if (java_object_set_field(view, NULL, "horizontal", link) != 0) {
        xml_view_free(root);
        return -1;
    }
    if (views_from_xml(rt, root->child, &children) != 0) {
        xml_view_free(root);
        return -1;
    }
    xml_view_free(root);
    memset(&link, 0, sizeof(link));
    link.l = children;
    if (java_object_set_field(view, NULL, "child", link) != 0 ||
        view_group_attach(parent, view, attach, &attached) != 0) {
        return -1;
    }
    result->l = attached;
    fprintf(stderr, "LayoutInflater.inflate view %p\n", (void *)result->l);
    return 0;
}

static JavaObject *child_at(JavaObject *parent, int32_t index)
{
    JValue link;
    JavaObject *view;
    int32_t i;

    memset(&link, 0, sizeof(link));
    if (index < 0 || java_object_get_field(parent, NULL, "child", &link) != 0) {
        return NULL;
    }
    view = link.l;
    for (i = 0; java_object_check(view); i++) {
        if (i == index) {
            return view;
        }
        memset(&link, 0, sizeof(link));
        if (java_object_get_field(view, NULL, "next", &link) != 0) {
            return NULL;
        }
        view = link.l;
    }
    return NULL;
}

static JavaObject *find_in_list(JavaObject *view, uint32_t id)
{
    JValue link;

    for (; java_object_check(view);) {
        JavaObject *found;

        if (native_views_has_id(view, id)) {
            return view;
        }
        memset(&link, 0, sizeof(link));
        if (java_object_get_field(view, NULL, "child", &link) == 0) {
            found = find_in_list(link.l, id);
            if (found != NULL) {
                return found;
            }
        }
        memset(&link, 0, sizeof(link));
        if (java_object_get_field(view, NULL, "next", &link) != 0) {
            break;
        }
        view = link.l;
    }
    return NULL;
}

static int native_get_child_count(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *view;
    JValue link;
    int32_t count;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    count = 0;
    for (view = child_at(args[0].l, 0); java_object_check(view); view = link.l) {
        memset(&link, 0, sizeof(link));
        java_object_get_field(view, NULL, "next", &link);
        count++;
    }
    result->i = count;
    return 0;
}

static int native_get_child_at(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *view;

    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    view = child_at(args[0].l, args[1].i);
    if (view == NULL) {
        return -1;
    }
    result->l = view;
    return 0;
}

static int native_view_find_view_by_id(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    result->l = find_in_list(args[0].l, (uint32_t)args[1].i);
    return 0;
}

int native_register_inflate(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Landroid/view/LayoutInflater;", "inflate", "(ILandroid/view/ViewGroup;Z)Landroid/view/View;",
         native_layout_inflate},
        {"Landroid/view/ViewGroup;", "getChildCount", "()I", native_get_child_count},
        {"Landroid/view/ViewGroup;", "getChildAt", "(I)Landroid/view/View;", native_get_child_at},
        {"Landroid/view/View;", "findViewById", "(I)Landroid/view/View;", native_view_find_view_by_id},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
