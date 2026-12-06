#include "native_internal.h"

#include <string.h>

static int is_view_group(const JavaObject *object)
{
    const char *class_desc = java_object_class(object);

    return class_desc != NULL && strcmp(class_desc, "Landroid/view/ViewGroup;") == 0;
}

static int view_in_list(JavaObject *head, JavaObject *view)
{
    JValue link;

    while (java_object_check(head)) {
        if (head == view) {
            return 1;
        }
        memset(&link, 0, sizeof(link));
        if (java_object_get_field(head, NULL, "next", &link) != 0 || !java_object_check(link.l)) {
            return 0;
        }
        head = link.l;
    }
    return 0;
}

static int add_view(JavaObject *parent, JavaObject *view)
{
    JValue link;
    JValue stored;
    JavaObject *tail;

    if (!is_view_group(parent) || !java_object_check(view) || parent == view) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(parent, NULL, "child", &stored) != 0 || !java_object_check(stored.l)) {
        memset(&link, 0, sizeof(link));
        link.l = view;
        return java_object_set_field(parent, NULL, "child", link);
    }
    if (view_in_list(stored.l, view)) {
        return -1;
    }
    tail = stored.l;
    memset(&link, 0, sizeof(link));
    while (java_object_get_field(tail, NULL, "next", &link) == 0 && java_object_check(link.l)) {
        tail = link.l;
        memset(&link, 0, sizeof(link));
    }
    memset(&link, 0, sizeof(link));
    link.l = view;
    return java_object_set_field(tail, NULL, "next", link);
}

int view_group_attach(JavaObject *parent, JavaObject *view, int attach, JavaObject **out)
{
    if (out == NULL || !java_object_check(view)) {
        return -1;
    }
    if (attach) {
        if (add_view(parent, view) != 0) {
            return -1;
        }
        *out = parent;
        return 0;
    }
    *out = view;
    return 0;
}
