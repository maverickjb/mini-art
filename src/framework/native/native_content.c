#include "native_activity_internal.h"
#include "platform_view.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static JavaObject *touch_view;
static JavaObject *touch_event;

void native_views_reset(void)
{
    platform_view_reset_map();
}

char *native_views_text_utf8(const JavaObject *object)
{
    JValue stored;
    char *utf8;
    char *p;

    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(object, "Landroid/widget/TextView;", "text", &stored) != 0 ||
        !java_object_check(stored.l)) {
        return NULL;
    }
    utf8 = java_string_utf8(stored.l);
    if (utf8 == NULL) {
        return NULL;
    }
    /* android:textAllCaps — keep stored text; transform only for display. */
    memset(&stored, 0, sizeof(stored));
    if (java_object_has_field(object, NULL, "allCaps") &&
        java_object_get_field(object, NULL, "allCaps", &stored) == 0 && stored.i) {
        for (p = utf8; *p != '\0'; p++) {
            if (*p >= 'a' && *p <= 'z') {
                *p = (char)(*p - ('a' - 'A'));
            }
        }
    }
    return utf8;
}

static void on_view_touch(float x, float y, int action)
{
    Runtime *rt = native_activity_runtime();
    ArtMethod *method;
    JValue args[2];
    JValue result;
    JValue field;
    const char *kind = action == 0 ? "down" : action == 1 ? "up" : "move";

    if (rt == NULL || !java_object_check(touch_view)) {
        return;
    }
    if (!java_object_check(touch_event)) {
        touch_event = java_object_new(rt, "Landroid/view/MotionEvent;");
        if (touch_event == NULL) {
            return;
        }
    }
    memset(&field, 0, sizeof(field));
    field.f = x;
    if (java_object_set_field(touch_event, NULL, "x", field) != 0) {
        return;
    }
    field.f = y;
    if (java_object_set_field(touch_event, NULL, "y", field) != 0) {
        return;
    }
    memset(&field, 0, sizeof(field));
    field.i = action;
    if (java_object_set_field(touch_event, NULL, "action", field) != 0) {
        return;
    }
    method = runtime_find_method(rt, java_object_class(touch_view), "onTouchEvent",
                                 "(Landroid/view/MotionEvent;)Z");
    if (method == NULL) {
        fprintf(stderr, "no onTouchEvent on %s\n", java_object_class(touch_view));
        return;
    }
    memset(args, 0, sizeof(args));
    memset(&result, 0, sizeof(result));
    args[0].l = touch_view;
    args[1].l = touch_event;
    fprintf(stderr, "onTouchEvent %s %g %g\n", kind, x, y);
    if (runtime_invoke(rt, method, args, &result) != 0) {
        fprintf(stderr, "onTouchEvent failed\n");
    }
}

static void on_button_click(void *user)
{
    Runtime *rt = native_activity_runtime();
    JavaObject *button = user;
    JavaObject *listener;
    ArtMethod *method;
    JValue args[2];
    JValue stored;
    JValue result;

    if (!java_object_check(button) || rt == NULL) {
        return;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(button, "Landroid/view/View;", "mOnClickListener", &stored) != 0) {
        return;
    }
    listener = stored.l;
    if (!java_object_check(listener)) {
        return;
    }
    method = runtime_find_method(rt, java_object_class(listener), "onClick",
                                 "(Landroid/view/View;)V");
    if (method == NULL) {
        fprintf(stderr, "no onClick on %s\n", java_object_class(listener));
        return;
    }
    memset(args, 0, sizeof(args));
    memset(&result, 0, sizeof(result));
    args[0].l = listener;
    args[1].l = button;
    if (runtime_invoke(rt, method, args, &result) != 0) {
        fprintf(stderr, "onClick failed\n");
    }
}

static int native_set_content_view_object(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result);

/*
 * setContentView(layoutId): inflate then platform_sync_tree.
 * Inflate boundary: docs/inflate-boundary.md — sync must stay post-inflate only.
 */
static int native_set_content_view(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    uint32_t id;
    const char *path;
    char fallback[64];
    const char *entry;
    uint8_t *xml = NULL;
    size_t xml_size = 0;
    XmlView *root = NULL;
    JavaObject *view = NULL;
    JValue argv[2];

    (void)result;
    if (argc < 2 || native_activity_apk() == NULL) {
        return -1;
    }
    id = (uint32_t)args[1].i;
    path = runtime_resource_string(rt, id);
    fprintf(stderr, "setContentView %#x %s\n", id, path != NULL ? path : "");
    if (path != NULL && strncmp(path, "res/", 4) == 0) {
        entry = path;
    } else {
        snprintf(fallback, sizeof(fallback), "res/layout/activity_main.xml");
        entry = fallback;
    }
    if (apk_read_entry(native_activity_apk(), entry, &xml, &xml_size) != 0 ||
        binary_xml_views(xml, xml_size, &root) != 0) {
        fprintf(stderr, "failed to inflate %s\n", entry);
        free(xml);
        return -1;
    }
    free(xml);
    native_views_reset();
    {
        /*
         * Prefer Activity.layoutInflater (Factory2 lives there). Do not
         * runtime_invoke the native getLayoutInflater — interpreter_invoke
         * rejects natives; read the field AppCompat / onCreate already set.
         */
        JavaObject *inflater = NULL;
        JValue stored;

        memset(&stored, 0, sizeof(stored));
        if (java_object_get_field(args[0].l, NULL, "layoutInflater", &stored) == 0 &&
            java_object_check(stored.l)) {
            inflater = stored.l;
            fprintf(stderr, "setContentView using Activity LayoutInflater %p\n", (void *)inflater);
        } else {
            /*
             * App never called getLayoutInflater (no Factory2). Still bind a
             * Context-aware inflater onto the Activity for Theme / later Factory2.
             */
            ArtNativeFn get_fn = NULL;
            JValue inv_args[1];
            JValue inv_result;
            ArtMethod *resolved;

            resolved = runtime_resolve_virtual(rt, java_object_class(args[0].l), "getLayoutInflater",
                                               "()Landroid/view/LayoutInflater;");
            if (resolved != NULL && art_method_is_native(resolved)) {
                get_fn = art_method_native(resolved);
            }
            if (get_fn != NULL) {
                memset(inv_args, 0, sizeof(inv_args));
                memset(&inv_result, 0, sizeof(inv_result));
                inv_args[0].l = args[0].l;
                if (get_fn(rt, inv_args, 1, &inv_result) == 0 && java_object_check(inv_result.l)) {
                    inflater = inv_result.l;
                    fprintf(stderr, "setContentView created Activity LayoutInflater %p\n",
                            (void *)inflater);
                }
            }
            if (inflater == NULL) {
                fprintf(stderr, "setContentView: bare inflate (no Activity LayoutInflater)\n");
            }
        }
        if (native_inflate_xml_root_with_inflater(rt, root, inflater, &view) != 0 ||
            !java_object_check(view)) {
            fprintf(stderr, "failed to build view tree for %s\n", entry);
            xml_view_free(root);
            return -1;
        }
    }
    xml_view_free(root);
    memset(argv, 0, sizeof(argv));
    argv[0] = args[0];
    argv[1].l = view;
    return native_set_content_view_object(rt, argv, 2, result);
}

static int surface_created(Runtime *rt, JavaObject *view)
{
    JValue stored;
    JavaObject *holder;
    JavaObject *callback;
    ArtMethod *method;
    JValue args[2];
    JValue result;

    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(view, NULL, "holder", &stored) != 0) {
        return -1;
    }
    holder = stored.l;
    if (!java_object_check(holder)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(holder, "Landroid/view/SurfaceHolder;", "mCallback", &stored) != 0) {
        return -1;
    }
    callback = stored.l;
    if (!java_object_check(callback)) {
        return 0;
    }
    method = runtime_find_method(rt, java_object_class(callback), "surfaceCreated",
                                 "(Landroid/view/SurfaceHolder;)V");
    if (method == NULL) {
        fprintf(stderr, "no surfaceCreated on %s\n", java_object_class(callback));
        return -1;
    }
    memset(args, 0, sizeof(args));
    memset(&result, 0, sizeof(result));
    args[0].l = callback;
    args[1].l = holder;
    fprintf(stderr, "SurfaceHolder.Callback.surfaceCreated %s\n", java_object_class(callback));
    return runtime_invoke(rt, method, args, &result);
}

/* Window used by the current display path. Density is 1, so these are layout px. */
enum { CONTENT_WIDTH = 480, CONTENT_HEIGHT = 800 };

static int field_int(const JavaObject *object, const char *name, int32_t *out)
{
    JValue stored;

    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(object, NULL, name, &stored) != 0) {
        return -1;
    }
    *out = stored.i;
    return 0;
}

static void log_java_frames(Runtime *rt, JavaObject *view)
{
    int32_t left = 0;
    int32_t top = 0;
    int32_t right = 0;
    int32_t bottom = 0;
    int32_t measured_width = 0;
    int32_t measured_height = 0;
    int32_t count = 0;
    int32_t i;
    const char *class_desc;

    if (rt == NULL || !java_object_check(view)) {
        return;
    }
    class_desc = java_object_class(view);
    field_int(view, "mLeft", &left);
    field_int(view, "mTop", &top);
    field_int(view, "mRight", &right);
    field_int(view, "mBottom", &bottom);
    field_int(view, "mMeasuredWidth", &measured_width);
    field_int(view, "mMeasuredHeight", &measured_height);
    fprintf(stderr, "java frame %s %d,%d-%d,%d measured %dx%d\n",
            class_desc != NULL ? class_desc : "?", left, top, right, bottom,
            measured_width & 0x00ffffff, measured_height & 0x00ffffff);
    if (class_desc == NULL ||
        runtime_is_assignable(rt, class_desc, "Landroid/view/ViewGroup;") == 0) {
        return;
    }
    if (view_group_child_count(rt, view, &count) != 0) {
        return;
    }
    for (i = 0; i < count; i++) {
        log_java_frames(rt, view_group_child_at(rt, view, i));
    }
}

void native_layout_content(Runtime *rt, JavaObject *root)
{
    ArtMethod *method;
    JValue args[3];

    if (rt == NULL || !java_object_check(root)) {
        return;
    }
    method = runtime_find_method(rt, "Landroid/view/ViewRootImpl;", "setContentRoot",
                                 "(Landroid/view/View;II)V");
    if (method == NULL) {
        fprintf(stderr, "java traversal missing ViewRootImpl.setContentRoot\n");
        return;
    }
    memset(args, 0, sizeof(args));
    args[0].l = root;
    args[1].i = CONTENT_WIDTH;
    args[2].i = CONTENT_HEIGHT;
    fprintf(stderr, "java traversal %dx%d %s\n", CONTENT_WIDTH, CONTENT_HEIGHT,
            java_object_class(root));
    if (runtime_invoke(rt, method, args, NULL) != 0) {
        fprintf(stderr, "java traversal failed\n");
    }
}

static int native_view_root_dispatch_mirror(Runtime *rt, const JValue *args, uint32_t argc,
                                            JValue *result)
{
    JavaObject *root;

    (void)result;
    if (argc < 2 || !java_object_check(args[1].l)) {
        return -1;
    }
    root = args[1].l;
    fprintf(stderr, "java traversal mirror %s\n", java_object_class(root));
    log_java_frames(rt, root);
    platform_mirror_frames(rt, root);
    platform_view_update_layout();
    return 0;
}

static int native_set_content_view_object(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    PlatformView screen;
    JValue stored;

    (void)result;
    if (argc < 2 || !java_object_check(args[0].l) || !java_object_check(args[1].l)) {
        return -1;
    }
    platform_view_on_click(on_button_click);
    screen = platform_content_root();
    if (screen == NULL) {
        return -1;
    }
    native_apply_window_background(rt, args[0].l, screen);
    platform_sync_tree(rt, screen, args[1].l);
    native_layout_content(rt, args[1].l);
    native_activity_mark_content_open();
    memset(&stored, 0, sizeof(stored));
    stored.l = args[1].l;
    if (java_object_set_field(args[0].l, "Landroid/app/Activity;", "mContentView", stored) != 0) {
        fprintf(stderr, "setContentView mContentView field failed\n");
        return -1;
    }
    fprintf(stderr, "setContentView %s\n", java_object_class(args[1].l));
    platform_set_touch_handler(on_view_touch);
    touch_view = args[1].l;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[1].l, NULL, "holder", &stored) == 0 && java_object_check(stored.l)) {
        return surface_created(rt, args[1].l);
    }
    return 0;
}

static int native_view_invalidate(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)result;
    if (argc < 1 || !java_object_check(args[0].l)) {
        return -1;
    }
    platform_sync_view_display(args[0].l);
    return 0;
}

static int native_window_set_content_view_object(Runtime *rt, const JValue *args, uint32_t argc,
                                                 JValue *result)
{
    JValue callback;
    JValue activity_args[2];
    JavaObject *decor;
    JavaObject *content;

    if (argc < 2 || !java_object_check(args[0].l) || !java_object_check(args[1].l)) {
        return -1;
    }
    decor = native_window_ensure_decor(rt, args[0].l);
    /*
     * AppCompat moves android.R.id.content onto ContentFrameLayout before
     * Window.setContentView. Keep installing into the host created with the
     * decor, even after that id no longer names it.
     */
    content = NULL;
    {
        JValue host;

        memset(&host, 0, sizeof(host));
        java_object_get_field(args[0].l, NULL, "contentParent", &host);
        if (java_object_check(host.l)) {
            content = host.l;
        }
    }
    if (!java_object_check(content)) {
        content = view_find_by_id(rt, decor, 0x01020002);
    }
    if (!java_object_check(content)) {
        content = decor;
    }
    if (java_object_check(content) && content != args[1].l) {
        if (view_group_remove_all_views(rt, content) != 0 ||
            view_group_add_child(rt, content, args[1].l) != 0) {
            fprintf(stderr, "Window.setContentView failed to install content parent\n");
            return -1;
        }
    }
    memset(&callback, 0, sizeof(callback));
    java_object_get_field(args[0].l, "Landroid/view/Window;", "callback", &callback);
    if (!java_object_check(callback.l)) {
        java_object_get_field(args[0].l, NULL, "callback", &callback);
    }
    if (java_object_check(native_activity_current())) {
        memset(activity_args, 0, sizeof(activity_args));
        activity_args[0].l = native_activity_current();
        activity_args[1].l = args[1].l;
        return native_set_content_view_object(rt, activity_args, 2, result);
    }
    if (java_object_check(callback.l)) {
        memset(activity_args, 0, sizeof(activity_args));
        activity_args[0].l = callback.l;
        activity_args[1].l = args[1].l;
        return native_set_content_view_object(rt, activity_args, 2, result);
    }
    return native_set_content_view_object(rt, args, argc, result);
}

static int native_window_set_content_view(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    JValue callback;
    JValue activity_args[2];

    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&callback, 0, sizeof(callback));
    java_object_get_field(args[0].l, "Landroid/view/Window;", "callback", &callback);
    if (java_object_check(native_activity_current())) {
        memset(activity_args, 0, sizeof(activity_args));
        activity_args[0].l = native_activity_current();
        activity_args[1].i = args[1].i;
        return native_set_content_view(rt, activity_args, 2, result);
    }
    if (java_object_check(callback.l)) {
        memset(activity_args, 0, sizeof(activity_args));
        activity_args[0].l = callback.l;
        activity_args[1].i = args[1].i;
        return native_set_content_view(rt, activity_args, 2, result);
    }
    return native_set_content_view(rt, args, argc, result);
}

void native_apply_window_background(Runtime *rt, JavaObject *activity, void *screen)
{
    JavaObject *window;
    ArtMethod *get_window;
    ArtMethod *apply;
    JValue stored;
    JValue invoke_args[1];
    JValue invoke_result;
    int32_t color = 0;

    if (rt == NULL || screen == NULL) {
        return;
    }
    if (!java_object_check(activity) ||
        runtime_is_assignable(rt, java_object_class(activity), "Landroid/app/Activity;") == 0) {
        activity = native_activity_current();
    }
    if (!java_object_check(activity)) {
        return;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(activity, NULL, "window", &stored) != 0 ||
        !java_object_check(stored.l)) {
        get_window = runtime_find_method(rt, java_object_class(activity), "getWindow",
                                         "()Landroid/view/Window;");
        if (get_window == NULL) {
            return;
        }
        memset(invoke_args, 0, sizeof(invoke_args));
        memset(&invoke_result, 0, sizeof(invoke_result));
        invoke_args[0].l = activity;
        if (runtime_invoke(rt, get_window, invoke_args, &invoke_result) != 0 ||
            !java_object_check(invoke_result.l)) {
            return;
        }
        window = invoke_result.l;
    } else {
        window = stored.l;
    }
    apply = runtime_find_method(rt, "Landroid/view/Window;", "applyThemeBackground", "()V");
    if (apply != NULL) {
        memset(invoke_args, 0, sizeof(invoke_args));
        invoke_args[0].l = window;
        if (runtime_invoke(rt, apply, invoke_args, NULL) != 0) {
            fprintf(stderr, "Window.applyThemeBackground failed\n");
        }
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(window, NULL, "backgroundColor", &stored) == 0) {
        color = stored.i;
    }
    if (color != 0) {
        platform_view_set_bg_color(screen, (uint32_t)color);
        fprintf(stderr, "window background %#x\n", (unsigned)color);
    }
}

int native_register_content(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Landroid/app/Activity;", "setContentView", "(I)V", native_set_content_view},
        {"Landroid/app/Activity;", "setContentView", "(Landroid/view/View;)V",
         native_set_content_view_object},
        {"Landroid/view/Window;", "setContentView", "(Landroid/view/View;)V",
         native_window_set_content_view_object},
        {"Landroid/view/Window;", "setContentView", "(I)V", native_window_set_content_view},
        {"Landroid/view/View;", "invalidate", "()V", native_view_invalidate},
        {"Landroid/view/ViewRootImpl;", "dispatchMirror", "(Landroid/view/View;)V",
         native_view_root_dispatch_mirror},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
