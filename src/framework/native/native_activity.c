#include "native_internal.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const Apk *current_apk;
static Runtime *current_rt;
static JavaObject *content_views[256];
static int content_view_count;
static int content_open;
static JavaObject *touch_view;
static JavaObject *touch_event;

static void on_view_touch(float x, float y, int action)
{
    ArtMethod *method;
    JValue args[2];
    JValue result;
    JValue field;
    const char *kind = action == 0 ? "down" : action == 1 ? "up" : "move";

    if (current_rt == NULL || !java_object_check(touch_view)) {
        return;
    }
    if (!java_object_check(touch_event)) {
        touch_event = java_object_new(current_rt, "Landroid/view/MotionEvent;");
        if (touch_event == NULL) {
            return;
        }
    }
    memset(&field, 0, sizeof(field));
    field.f = x;
    if (java_object_set_field(touch_event, "x", field) != 0) {
        return;
    }
    field.f = y;
    if (java_object_set_field(touch_event, "y", field) != 0) {
        return;
    }
    memset(&field, 0, sizeof(field));
    field.i = action;
    if (java_object_set_field(touch_event, "action", field) != 0) {
        return;
    }
    method = runtime_find_method(current_rt, java_object_class(touch_view), "onTouchEvent",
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
    if (runtime_invoke(current_rt, method, args, &result) != 0) {
        fprintf(stderr, "onTouchEvent failed\n");
    }
}

int native_return_void(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)args;
    (void)argc;
    (void)result;
    return 0;
}

static int native_request_window_feature(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    (void)rt;
    if (argc < 2 || result == NULL) {
        return -1;
    }
    fprintf(stderr, "requestWindowFeature %d\n", args[1].i);
    result->i = 1;
    return 0;
}

static int native_get_window(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *activity;
    JavaObject *window;
    JValue stored;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    activity = args[0].l;
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(activity, "window", &stored);
    if (!java_object_check(stored.l)) {
        window = java_object_new(rt, "Landroid/view/Window;");
        if (window == NULL) {
            return -1;
        }
        stored.l = window;
        if (java_object_set_field(activity, "window", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "getWindow\n");
    result->l = stored.l;
    return 0;
}

static int native_get_layout_inflater(Runtime *rt, const JValue *args, uint32_t argc,
                                      JValue *result)
{
    JavaObject *activity;
    JavaObject *inflater;
    JValue stored;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    activity = args[0].l;
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(activity, "layoutInflater", &stored);
    if (!java_object_check(stored.l)) {
        inflater = java_object_new(rt, "Landroid/view/LayoutInflater;");
        if (inflater == NULL) {
            return -1;
        }
        stored.l = inflater;
        if (java_object_set_field(activity, "layoutInflater", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "getLayoutInflater\n");
    result->l = stored.l;
    return 0;
}

static int native_window_add_flags(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)result;
    if (argc < 2) {
        return -1;
    }
    fprintf(stderr, "Window.addFlags %#x\n", (unsigned)args[1].i);
    return 0;
}

static int native_get_shared_preferences(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    JavaObject *prefs;
    const char *name;

    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    name = native_arg_text(args, 1);
    prefs = java_object_new(rt, "Landroid/content/SharedPreferences;");
    if (prefs == NULL) {
        return -1;
    }
    java_object_set_text(prefs, name);
    fprintf(stderr, "getSharedPreferences %s mode=%d\n", name, args[2].i);
    result->l = prefs;
    return 0;
}

static int native_prefs_get_int(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *key;

    (void)rt;
    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    key = native_arg_text(args, 1);
    result->i = args[2].i;
    fprintf(stderr, "SharedPreferences.getInt %s default=%d\n", key, result->i);
    return 0;
}

static int native_get_application_context(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    (void)rt;
    if (argc < 1 || result == NULL) {
        return -1;
    }
    *result = args[0];
    return 0;
}

const Apk *native_activity_apk(void)
{
    return current_apk;
}

void native_activity_prepare(const Apk *apk, Runtime *rt)
{
    current_apk = apk;
    current_rt = rt;
    content_view_count = 0;
    content_open = 0;
}

int native_activity_content_open(void)
{
    return content_open;
}

void native_activity_clear(void)
{
    current_apk = NULL;
    current_rt = NULL;
}

static void remember_view(JavaObject *object)
{
    if (object != NULL && content_view_count < (int)(sizeof(content_views) / sizeof(content_views[0]))) {
        content_views[content_view_count++] = object;
    }
}

static JavaObject *find_view(uint32_t id)
{
    int i;

    for (i = 0; i < content_view_count; i++) {
        if (java_object_has_id(content_views[i], id)) {
            return content_views[i];
        }
    }
    return NULL;
}

static void build_views(void *parent, const XmlView *node)
{
    for (; node != NULL; node = node->next) {
        if (node->kind == XML_VIEW_BUTTON || node->kind == XML_VIEW_TEXT) {
            const char *class_desc = node->kind == XML_VIEW_BUTTON ? "Landroid/widget/Button;"
                                                                   : "Landroid/widget/TextView;";
            JavaObject *object = java_object_new(current_rt, class_desc);
            void *widget;

            if (object == NULL) {
                continue;
            }
            java_object_set_text(object, node->text);
            if (node->id != 0) {
                java_object_set_id(object, node->id);
            }
            if (node->kind == XML_VIEW_BUTTON) {
                widget = ui_content_button(parent, node->text, object);
            } else {
                widget = ui_content_label(parent, node->text);
            }
            java_object_set_widget(object, widget);
            remember_view(object);
        } else {
            void *box = ui_content_box(parent, node->horizontal);
            build_views(box, node->child);
        }
    }
}

static void on_button_click(void *user)
{
    JavaObject *button = user;
    JavaObject *listener;
    ArtMethod *method;
    JValue args[2];
    JValue result;

    if (!java_object_check(button) || current_rt == NULL) {
        return;
    }
    listener = java_object_listener(button);
    if (!java_object_check(listener)) {
        return;
    }
    method = runtime_find_method(current_rt, java_object_class(listener), "onClick",
                                 "(Landroid/view/View;)V");
    if (method == NULL) {
        fprintf(stderr, "no onClick on %s\n", java_object_class(listener));
        return;
    }
    memset(args, 0, sizeof(args));
    memset(&result, 0, sizeof(result));
    args[0].l = listener;
    args[1].l = button;
    if (runtime_invoke(current_rt, method, args, &result) != 0) {
        fprintf(stderr, "onClick failed\n");
    }
}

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
    return java_object_set_field(object, name, link);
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
            java_object_set_text(object, node->text);
            if (node->id != 0) {
                java_object_set_id(object, node->id);
            }
            if (set_constraint(object, "constraintTop", node->constraint_top) != 0 ||
                set_constraint(object, "constraintBottom", node->constraint_bottom) != 0 ||
                set_constraint(object, "constraintLeft", node->constraint_left) != 0 ||
                set_constraint(object, "constraintRight", node->constraint_right) != 0) {
                return -1;
            }
            remember_view(object);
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
            if (node->id != 0) {
                java_object_set_id(object, node->id);
            }
            memset(&link, 0, sizeof(link));
            link.i = node->horizontal;
            if (java_object_set_field(object, "horizontal", link) != 0) {
                return -1;
            }
            memset(&link, 0, sizeof(link));
            link.l = child;
            if (java_object_set_field(object, "child", link) != 0) {
                return -1;
            }
        }
        if (first == NULL) {
            first = object;
        }
        if (previous != NULL) {
            memset(&link, 0, sizeof(link));
            link.l = object;
            if (java_object_set_field(previous, "next", link) != 0) {
                return -1;
            }
        }
        previous = object;
    }
    *out = first;
    return 0;
}

static int constraint_id(const JavaObject *object, const char *name, uint32_t *id)
{
    JValue link;

    memset(&link, 0, sizeof(link));
    if (java_object_get_field(object, name, &link) != 0 || link.i == 0) {
        return -1;
    }
    *id = (uint32_t)link.i;
    return 0;
}

static int centered_in_parent(const JavaObject *view, const JavaObject *parent)
{
    uint32_t top;
    uint32_t bottom;
    uint32_t left;
    uint32_t right;

    if (!java_object_check(parent) || constraint_id(view, "constraintTop", &top) != 0 ||
        constraint_id(view, "constraintBottom", &bottom) != 0 ||
        constraint_id(view, "constraintLeft", &left) != 0 ||
        constraint_id(view, "constraintRight", &right) != 0) {
        return 0;
    }
    return top == bottom && top == left && top == right && java_object_has_id(parent, top);
}

static void show_java_views(void *parent, JavaObject *view, JavaObject *container)
{
    for (; java_object_check(view);) {
        const char *class_desc = java_object_class(view);
        JValue link;

        if (strcmp(class_desc, "Landroid/widget/Button;") == 0 ||
            strcmp(class_desc, "Landroid/widget/TextView;") == 0) {
            void *widget;
            if (strcmp(class_desc, "Landroid/widget/Button;") == 0) {
                widget = ui_content_button(parent, java_object_text(view), view);
            } else if (centered_in_parent(view, container)) {
                widget = ui_content_label_centered(parent, java_object_text(view));
            } else {
                widget = ui_content_label(parent, java_object_text(view));
            }
            java_object_set_widget(view, widget);
        } else {
            int horizontal = 0;
            void *box;
            memset(&link, 0, sizeof(link));
            if (java_object_get_field(view, "horizontal", &link) == 0) {
                horizontal = link.i;
            }
            box = ui_content_box(parent, horizontal);
            memset(&link, 0, sizeof(link));
            if (java_object_get_field(view, "child", &link) == 0) {
                show_java_views(box, link.l, view);
            }
        }
        memset(&link, 0, sizeof(link));
        if (java_object_get_field(view, "next", &link) != 0) {
            break;
        }
        view = link.l;
    }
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

    if (argc < 4 || result == NULL || current_apk == NULL) {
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
    if (apk_read_entry(current_apk, entry, &xml, &xml_size) != 0 ||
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
    if (root->id != 0) {
        java_object_set_id(view, root->id);
        remember_view(view);
    }
    memset(&link, 0, sizeof(link));
    link.i = root->horizontal;
    if (java_object_set_field(view, "horizontal", link) != 0) {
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
    if (java_object_set_field(view, "child", link) != 0 ||
        view_group_attach(parent, view, attach, &attached) != 0) {
        return -1;
    }
    result->l = attached;
    fprintf(stderr, "LayoutInflater.inflate view %p\n", (void *)result->l);
    return 0;
}

static int native_set_content_view(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    uint32_t id;
    const char *path;
    char fallback[64];
    const char *entry;
    uint8_t *xml = NULL;
    size_t xml_size = 0;
    XmlView *root = NULL;
    void *screen;
    void *parent;

    (void)result;
    if (argc < 2 || current_apk == NULL) {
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
    if (apk_read_entry(current_apk, entry, &xml, &xml_size) != 0 ||
        binary_xml_views(xml, xml_size, &root) != 0) {
        fprintf(stderr, "failed to inflate %s\n", entry);
        free(xml);
        return -1;
    }
    free(xml);
    ui_content_on_click(on_button_click);
    screen = ui_content_begin();
    if (screen == NULL) {
        xml_view_free(root);
        return -1;
    }
    parent = screen;
    if (root->horizontal) {
        parent = ui_content_box(screen, 1);
    }
    build_views(parent, root->child);
    fprintf(stderr, "content view: %d widgets\n", content_view_count);
    xml_view_free(root);
    content_open = 1;
    return 0;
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
    if (java_object_get_field(view, "holder", &stored) != 0) {
        return -1;
    }
    holder = stored.l;
    if (!java_object_check(holder)) {
        return -1;
    }
    callback = java_object_listener(holder);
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

static int native_set_content_view_object(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    void *screen;
    JValue stored;

    (void)result;
    if (argc < 2 || !java_object_check(args[0].l) || !java_object_check(args[1].l) ||
        java_object_set_field(args[0].l, "content", args[1]) != 0) {
        return -1;
    }
    ui_content_on_click(on_button_click);
    screen = ui_content_begin();
    if (screen == NULL) {
        return -1;
    }
    show_java_views(screen, args[1].l, NULL);
    content_open = 1;
    fprintf(stderr, "setContentView %s widgets %d\n", java_object_class(args[1].l),
            content_view_count);
    ui_set_touch_handler(on_view_touch);
    touch_view = args[1].l;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[1].l, "holder", &stored) == 0 && java_object_check(stored.l)) {
        return surface_created(rt, args[1].l);
    }
    return 0;
}

static int native_set_title(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *text;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[1].l)) {
        return -1;
    }
    text = java_object_text(args[1].l);
    ui_set_title(text);
    fprintf(stderr, "Activity.setTitle %s\n", text);
    return 0;
}

static int native_set_title_resource(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *text;

    (void)result;
    if (argc < 2) {
        return -1;
    }
    text = runtime_resource_string(rt, (uint32_t)args[1].i);
    if (text == NULL) {
        return -1;
    }
    ui_set_title(text);
    fprintf(stderr, "Activity.setTitle %#x %s\n", (unsigned)args[1].i, text);
    return 0;
}

static JavaObject *child_at(JavaObject *parent, int32_t index)
{
    JValue link;
    JavaObject *view;
    int32_t i;

    memset(&link, 0, sizeof(link));
    if (index < 0 || java_object_get_field(parent, "child", &link) != 0) {
        return NULL;
    }
    view = link.l;
    for (i = 0; java_object_check(view); i++) {
        if (i == index) {
            return view;
        }
        memset(&link, 0, sizeof(link));
        if (java_object_get_field(view, "next", &link) != 0) {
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

        if (java_object_has_id(view, id)) {
            return view;
        }
        memset(&link, 0, sizeof(link));
        if (java_object_get_field(view, "child", &link) == 0) {
            found = find_in_list(link.l, id);
            if (found != NULL) {
                return found;
            }
        }
        memset(&link, 0, sizeof(link));
        if (java_object_get_field(view, "next", &link) != 0) {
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
        java_object_get_field(view, "next", &link);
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

static int native_find_view_by_id(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *view;

    (void)rt;
    if (argc < 2 || result == NULL) {
        return -1;
    }
    view = find_view((uint32_t)args[1].i);
    if (view == NULL) {
        fprintf(stderr, "findViewById %#x missing\n", (unsigned)args[1].i);
        return -1;
    }
    result->l = view;
    return 0;
}

int native_register_activity(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Landroid/app/Activity;", "<init>", "()V", native_return_void},
        {"Landroid/app/Activity;", "onCreate", "(Landroid/os/Bundle;)V", native_return_void},
        {"Landroid/app/Activity;", "requestWindowFeature", "(I)Z", native_request_window_feature},
        {"Landroid/app/Activity;", "getWindow", "()Landroid/view/Window;", native_get_window},
        {"Landroid/app/Activity;", "getLayoutInflater", "()Landroid/view/LayoutInflater;",
         native_get_layout_inflater},
        {"Landroid/view/Window;", "addFlags", "(I)V", native_window_add_flags},
        {"Landroid/view/LayoutInflater;", "inflate", "(ILandroid/view/ViewGroup;Z)Landroid/view/View;",
         native_layout_inflate},
        {"Landroid/view/ViewGroup;", "getChildCount", "()I", native_get_child_count},
        {"Landroid/view/ViewGroup;", "getChildAt", "(I)Landroid/view/View;", native_get_child_at},
        {"Landroid/view/View;", "findViewById", "(I)Landroid/view/View;", native_view_find_view_by_id},
        {"Landroid/app/Activity;", "finish", "()V", native_return_void},
        {"Landroid/app/Activity;", "setContentView", "(I)V", native_set_content_view},
        {"Landroid/app/Activity;", "setContentView", "(Landroid/view/View;)V",
         native_set_content_view_object},
        {"Landroid/app/Activity;", "setTitle", "(Ljava/lang/CharSequence;)V", native_set_title},
        {"Landroid/app/Activity;", "setTitle", "(I)V", native_set_title_resource},
        {"Landroid/app/Activity;", "findViewById", "(I)Landroid/view/View;", native_find_view_by_id},
        {"Landroidx/appcompat/app/AppCompatActivity;", "<init>", "()V", native_return_void},
        {"Landroidx/appcompat/app/AppCompatActivity;", "onCreate", "(Landroid/os/Bundle;)V",
         native_return_void},
        {"Landroidx/appcompat/app/AppCompatActivity;", "setContentView", "(I)V", native_set_content_view},
        {"Landroidx/appcompat/app/AppCompatActivity;", "setContentView", "(Landroid/view/View;)V",
         native_set_content_view_object},
        {"Landroidx/appcompat/app/AppCompatActivity;", "getLayoutInflater",
         "()Landroid/view/LayoutInflater;", native_get_layout_inflater},
        {"Landroidx/appcompat/app/AppCompatActivity;", "setTitle", "(Ljava/lang/CharSequence;)V",
         native_set_title},
        {"Landroidx/appcompat/app/AppCompatActivity;", "setTitle", "(I)V", native_set_title_resource},
        {"Landroidx/appcompat/app/AppCompatActivity;", "findViewById", "(I)Landroid/view/View;",
         native_find_view_by_id},
        {"Landroid/content/Context;", "getApplicationContext", "()Landroid/content/Context;",
         native_get_application_context},
        {"Landroid/content/Context;", "getSharedPreferences",
         "(Ljava/lang/String;I)Landroid/content/SharedPreferences;", native_get_shared_preferences},
        {"Landroid/content/SharedPreferences;", "getInt", "(Ljava/lang/String;I)I",
         native_prefs_get_int},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
