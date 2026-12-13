#include "native_activity_internal.h"
#include "platform_view.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static JavaObject *content_views[256];
static int content_view_count;
static JavaObject *widget_views[256];
static void *widget_objects[256];
static int widget_count;
static JavaObject *touch_view;
static JavaObject *touch_event;

void native_views_reset(void)
{
    content_view_count = 0;
    widget_count = 0;
}

void native_views_remember(JavaObject *object)
{
    if (object != NULL && content_view_count < (int)(sizeof(content_views) / sizeof(content_views[0]))) {
        content_views[content_view_count++] = object;
    }
}

int native_views_set_id(JavaObject *object, uint32_t id)
{
    JValue stored;

    if (id == 0) {
        return 0;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = (int32_t)id;
    return java_object_set_field(object, "Landroid/view/View;", "mID", stored);
}

int native_views_set_text(Runtime *rt, JavaObject *object, const char *text)
{
    JavaObject *value;
    JValue stored;

    value = native_new_string(rt, text != NULL ? text : "");
    if (value == NULL) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = value;
    return java_object_set_field(object, "Landroid/widget/TextView;", "text", stored);
}

char *native_views_text_utf8(const JavaObject *object)
{
    JValue stored;

    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(object, "Landroid/widget/TextView;", "text", &stored) != 0 ||
        !java_object_check(stored.l)) {
        return NULL;
    }
    return java_string_utf8(stored.l);
}

int native_views_has_id(const JavaObject *object, uint32_t id)
{
    JValue stored;

    if (!java_object_has_field(object, "Landroid/view/View;", "mID")) {
        return 0;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(object, "Landroid/view/View;", "mID", &stored) != 0) {
        return 0;
    }
    return (uint32_t)stored.i == id;
}

JavaObject *native_views_find(uint32_t id)
{
    int i;

    for (i = 0; i < content_view_count; i++) {
        if (native_views_has_id(content_views[i], id)) {
            return content_views[i];
        }
    }
    return NULL;
}

int native_views_count(void)
{
    return content_view_count;
}

void native_views_set_widget(JavaObject *object, void *widget)
{
    int i;

    if (!java_object_check(object)) {
        return;
    }
    for (i = 0; i < widget_count; i++) {
        if (widget_views[i] == object) {
            widget_objects[i] = widget;
            return;
        }
    }
    if (widget_count >= (int)(sizeof(widget_views) / sizeof(widget_views[0]))) {
        return;
    }
    widget_views[widget_count] = object;
    widget_objects[widget_count] = widget;
    widget_count++;
}

void *native_views_widget(const JavaObject *object)
{
    int i;

    for (i = 0; i < widget_count; i++) {
        if (widget_views[i] == object) {
            return widget_objects[i];
        }
    }
    return NULL;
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

static int text_view_style(const JavaObject *view, uint32_t *color, float *size, int *gravity,
                            uint32_t *background, int *has_background)
{
    JValue stored;

    if (!java_object_has_field(view, NULL, "textColor") && !java_object_has_field(view, NULL, "textSize") &&
        !java_object_has_field(view, NULL, "gravity") && !java_object_has_field(view, NULL, "backgroundColor")) {
        return 0;
    }
    *color = 0xffffffffu;
    *size = 28.0f;
    *gravity = 0;
    *background = 0;
    *has_background = 0;
    if (java_object_has_field(view, NULL, "textColor")) {
        java_object_get_field(view, NULL, "textColor", &stored);
        *color = (uint32_t)stored.i;
    }
    if (java_object_has_field(view, NULL, "textSize")) {
        java_object_get_field(view, NULL, "textSize", &stored);
        *size = stored.f;
    }
    if (java_object_has_field(view, NULL, "gravity")) {
        java_object_get_field(view, NULL, "gravity", &stored);
        *gravity = stored.i;
    }
    if (java_object_has_field(view, NULL, "backgroundColor")) {
        java_object_get_field(view, NULL, "backgroundColor", &stored);
        *background = (uint32_t)stored.i;
        *has_background = 1;
    }
    return 1;
}

static int view_is_group(Runtime *rt, const JavaObject *view)
{
    const char *class_desc = java_object_class(view);

    return class_desc != NULL &&
           runtime_is_assignable(rt, class_desc, "Landroid/view/ViewGroup;") != 0;
}

static int linear_is_horizontal(const JavaObject *view)
{
    JValue link;
    const char *class_desc = java_object_class(view);

    if (class_desc == NULL || strcmp(class_desc, "Landroid/widget/LinearLayout;") != 0) {
        return 0;
    }
    memset(&link, 0, sizeof(link));
    if (java_object_get_field(view, NULL, "mOrientation", &link) != 0) {
        return 0;
    }
    return link.i == 0;
}

static int field_int(const JavaObject *object, const char *name, int32_t *out)
{
    JValue link;

    memset(&link, 0, sizeof(link));
    if (java_object_get_field(object, NULL, name, &link) != 0) {
        return -1;
    }
    *out = link.i;
    return 0;
}

static void apply_view_padding(void *widget, const JavaObject *view)
{
    int32_t left = 0;
    int32_t top = 0;
    int32_t right = 0;
    int32_t bottom = 0;

    field_int(view, "mPaddingLeft", &left);
    field_int(view, "mPaddingTop", &top);
    field_int(view, "mPaddingRight", &right);
    field_int(view, "mPaddingBottom", &bottom);
    platform_view_set_padding(widget, left, top, right, bottom);
}

static void apply_layout_params(void *widget, const JavaObject *view)
{
    JValue stored;
    JavaObject *params;
    int32_t width = -2;
    int32_t height = -2;
    int32_t left = 0;
    int32_t top = 0;
    int32_t right = 0;
    int32_t bottom = 0;
    float weight = 0.0f;

    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(view, NULL, "mLayoutParams", &stored) != 0 ||
        !java_object_check(stored.l)) {
        return;
    }
    params = stored.l;
    field_int(params, "width", &width);
    field_int(params, "height", &height);
    field_int(params, "leftMargin", &left);
    field_int(params, "topMargin", &top);
    field_int(params, "rightMargin", &right);
    field_int(params, "bottomMargin", &bottom);
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(params, NULL, "weight", &stored) == 0) {
        weight = stored.f;
    }
    platform_view_set_layout(widget, width, height, left, top, right, bottom, weight);
}

static int group_child_count(Runtime *rt, JavaObject *parent, int32_t *out)
{
    ArtMethod *method;
    JValue args[1];
    JValue result;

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

static JavaObject *group_child_at(Runtime *rt, JavaObject *parent, int32_t index)
{
    ArtMethod *method;
    JValue args[2];
    JValue result;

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

static void show_java_views(Runtime *rt, void *parent, JavaObject *view)
{
    const char *class_desc;
    int32_t count;
    int32_t i;

    if (rt == NULL || !java_object_check(view)) {
        return;
    }
    class_desc = java_object_class(view);
    if (strcmp(class_desc, "Landroid/widget/Button;") == 0 ||
        strcmp(class_desc, "Landroid/widget/TextView;") == 0) {
        void *widget;
        uint32_t color;
        uint32_t background;
        float size;
        int gravity;
        int has_background;
        char *label = native_views_text_utf8(view);
        const char *text = label != NULL ? label : "";

        if (strcmp(class_desc, "Landroid/widget/Button;") == 0) {
            widget = platform_view_create_button(parent, text, view);
        } else if (text_view_style(view, &color, &size, &gravity, &background, &has_background)) {
            fprintf(stderr, "TextView style size=%g color=%#x bg=%#x gravity=%#x\n", size, color,
                    has_background ? background : 0u, gravity);
            widget = platform_view_create_label_styled(parent, text, color, size, gravity);
            if (has_background) {
                platform_view_set_bg_color(widget, background);
            }
        } else {
            widget = platform_view_create_label(parent, text);
        }
        free(label);
        apply_layout_params(widget, view);
        native_views_set_widget(view, widget);
        return;
    }
    if (!view_is_group(rt, view)) {
        return;
    }
    {
        int horizontal = linear_is_horizontal(view);
        int32_t gravity = 0;
        int32_t bg = 0;
        void *box = platform_view_create_group(parent, horizontal);
        void *child_parent = box;

        field_int(view, "mGravity", &gravity);
        platform_view_set_gravity(box, gravity, horizontal);
        apply_view_padding(box, view);
        if (field_int(view, "backgroundColor", &bg) == 0 &&
            java_object_has_field(view, NULL, "backgroundColor")) {
            platform_view_set_bg_color(box, (uint32_t)bg);
        }
        apply_layout_params(box, view);
        /* Pack wrap-content children so LinearLayout gravity can center the group. */
        if (gravity != 0) {
            child_parent = platform_view_create_pack(box, horizontal);
        }
        if (group_child_count(rt, view, &count) != 0) {
            return;
        }
        for (i = 0; i < count; i++) {
            show_java_views(rt, child_parent, group_child_at(rt, view, i));
        }
        platform_view_set_gravity(box, gravity, horizontal);
        if (gravity != 0 && child_parent != box) {
            platform_view_align_child(box, child_parent, gravity);
        }
    }
}

static int native_set_content_view_object(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result);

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
    if (native_inflate_xml_root(rt, root, &view) != 0 || !java_object_check(view)) {
        fprintf(stderr, "failed to build view tree for %s\n", entry);
        xml_view_free(root);
        return -1;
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

static int native_set_content_view_object(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    void *screen;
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
    show_java_views(rt, screen, args[1].l);
    native_activity_mark_content_open();
    fprintf(stderr, "setContentView %s widgets %d\n", java_object_class(args[1].l),
            native_views_count());
    ui_set_touch_handler(on_view_touch);
    touch_view = args[1].l;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[1].l, NULL, "holder", &stored) == 0 && java_object_check(stored.l)) {
        return surface_created(rt, args[1].l);
    }
    return 0;
}

static int native_find_view_by_id(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *view;

    (void)rt;
    if (argc < 2 || result == NULL) {
        return -1;
    }
    view = native_views_find((uint32_t)args[1].i);
    if (view == NULL) {
        fprintf(stderr, "findViewById %#x missing\n", (unsigned)args[1].i);
        return -1;
    }
    result->l = view;
    return 0;
}

static int native_text_view_set_text(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    void *widget;
    char *utf8;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = args[1].l;
    if (java_object_set_field(args[0].l, "Landroid/widget/TextView;", "text", stored) != 0) {
        fprintf(stderr, "TextView.setText field failed\n");
        return -1;
    }
    widget = native_views_widget(args[0].l);
    utf8 = java_object_check(args[1].l) ? java_string_utf8(args[1].l) : NULL;
    if (widget != NULL) {
        platform_view_set_text(widget, utf8 != NULL ? utf8 : "");
    }
    free(utf8);
    return 0;
}

static int native_text_view_set_text_color(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    JValue stored;
    void *widget;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = args[1].i;
    if (java_object_set_field(args[0].l, "Landroid/widget/TextView;", "textColor", stored) != 0) {
        return -1;
    }
    widget = native_views_widget(args[0].l);
    if (widget != NULL) {
        platform_view_set_text_color(widget, (uint32_t)args[1].i);
    }
    return 0;
}

int native_register_content(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Landroid/app/Activity;", "setContentView", "(I)V", native_set_content_view},
        {"Landroid/app/Activity;", "setContentView", "(Landroid/view/View;)V",
         native_set_content_view_object},
        {"Landroid/app/Activity;", "findViewById", "(I)Landroid/view/View;", native_find_view_by_id},
        {"Landroid/widget/TextView;", "setText", "(Ljava/lang/CharSequence;)V",
         native_text_view_set_text},
        {"Landroid/widget/TextView;", "setTextColor", "(I)V", native_text_view_set_text_color},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
