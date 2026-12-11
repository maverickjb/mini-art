#include "native_internal.h"

#include <string.h>

static int is_view_group(Runtime *rt, const JavaObject *object)
{
    const char *class_desc = java_object_class(object);

    return class_desc != NULL &&
           runtime_is_assignable(rt, class_desc, "Landroid/view/ViewGroup;") != 0;
}

static int add_view(Runtime *rt, JavaObject *parent, JavaObject *view)
{
    ArtMethod *method;
    JValue args[2];

    if (rt == NULL || !is_view_group(rt, parent) || !java_object_check(view) || parent == view) {
        return -1;
    }
    method = runtime_resolve_virtual(rt, java_object_class(parent), "addView",
                                     "(Landroid/view/View;)V");
    if (method == NULL) {
        return -1;
    }
    memset(args, 0, sizeof(args));
    args[0].l = parent;
    args[1].l = view;
    return runtime_invoke(rt, method, args, NULL);
}

int view_group_attach(Runtime *rt, JavaObject *parent, JavaObject *view, int attach,
                      JavaObject **out)
{
    if (out == NULL || !java_object_check(view)) {
        return -1;
    }
    if (attach) {
        if (add_view(rt, parent, view) != 0) {
            return -1;
        }
        *out = parent;
        return 0;
    }
    *out = view;
    return 0;
}

int view_group_add_child(Runtime *rt, JavaObject *parent, JavaObject *child)
{
    return add_view(rt, parent, child);
}
