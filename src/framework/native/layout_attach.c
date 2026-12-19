#include "native_internal.h"

#include <string.h>

/*
 * View parent/child ownership is Java ViewGroup.mChildren only.
 * C must mutate hierarchy through addView and read it through getChildCount/At.
 */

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

int view_group_child_count(Runtime *rt, JavaObject *parent, int32_t *out)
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

JavaObject *view_group_child_at(Runtime *rt, JavaObject *parent, int32_t index)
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

int view_group_remove_all_views(Runtime *rt, JavaObject *parent)
{
    ArtMethod *method;
    JValue args[1];

    if (rt == NULL || !is_view_group(rt, parent)) {
        return -1;
    }
    method = runtime_resolve_virtual(rt, java_object_class(parent), "removeAllViews", "()V");
    if (method == NULL) {
        return -1;
    }
    memset(args, 0, sizeof(args));
    args[0].l = parent;
    return runtime_invoke(rt, method, args, NULL);
}

JavaObject *view_find_by_id(Runtime *rt, JavaObject *view, int32_t id)
{
    ArtMethod *method;
    JValue args[2];
    JValue result;

    if (rt == NULL || !java_object_check(view)) {
        return NULL;
    }
    method = runtime_resolve_virtual(rt, java_object_class(view), "findViewById",
                                     "(I)Landroid/view/View;");
    if (method == NULL) {
        return NULL;
    }
    memset(args, 0, sizeof(args));
    memset(&result, 0, sizeof(result));
    args[0].l = view;
    args[1].i = id;
    if (runtime_invoke(rt, method, args, &result) != 0) {
        return NULL;
    }
    return result.l;
}
