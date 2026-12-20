#include "class_linker.h"
#include "native_internal.h"
#include "native_activity_internal.h"
#include "platform_view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const Apk *current_apk;
static Runtime *current_rt;
static int content_open;
static JavaObject *current_activity;

Runtime *native_activity_runtime(void)
{
    return current_rt;
}

void native_activity_mark_content_open(void)
{
    content_open = 1;
}

int native_return_void(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)args;
    (void)argc;
    (void)result;
    return 0;
}

static int native_typed_value_init(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)args;
    (void)argc;
    (void)result;
    fprintf(stderr, "TypedValue.<init>\n");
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
    current_activity = activity;
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(activity, NULL, "window", &stored);
    if (!java_object_check(stored.l)) {
        window = java_object_new(rt, "Landroid/view/Window;");
        if (window == NULL) {
            return -1;
        }
        stored.l = window;
        if (java_object_set_field(activity, NULL, "window", stored) != 0) {
            return -1;
        }
        {
            JValue callback;
            memset(&callback, 0, sizeof(callback));
            callback.l = activity;
            java_object_set_field(window, NULL, "callback", callback);
            java_object_set_field(window, NULL, "context", callback);
        }
        stored.l = window;
    } else {
        JValue context;
        memset(&context, 0, sizeof(context));
        context.l = activity;
        java_object_set_field(stored.l, NULL, "context", context);
    }
    fprintf(stderr, "getWindow\n");
    result->l = stored.l;
    return 0;
}

static int native_get_intent(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *intent;
    JavaObject *action;
    JValue stored;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "intent", &stored);
    if (!java_object_check(stored.l)) {
        intent = java_object_new(rt, "Landroid/content/Intent;");
        action = native_new_string(rt, "android.intent.action.MAIN");
        if (intent == NULL || action == NULL) {
            return -1;
        }
        memset(&stored, 0, sizeof(stored));
        stored.l = action;
        if (java_object_set_field(intent, NULL, "action", stored) != 0) {
            return -1;
        }
        stored.l = intent;
        if (java_object_set_field(args[0].l, NULL, "intent", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "getIntent android.intent.action.MAIN\n");
    result->l = stored.l;
    return 0;
}

static const char *intent_component_name(JavaObject *intent)
{
    JValue stored;

    memset(&stored, 0, sizeof(stored));
    java_object_get_field(intent, NULL, "component", &stored);
    if (!java_object_check(stored.l)) {
        return NULL;
    }
    return class_linker_descriptor(java_object_represented_class(stored.l));
}

static int native_intent_init_class(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    const char *component;

    (void)rt;
    (void)result;
    if (argc < 3 || !java_object_check(args[0].l) || !java_object_check(args[1].l) ||
        !java_object_check(args[2].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = args[2].l;
    if (java_object_set_field(args[0].l, NULL, "component", stored) != 0) {
        return -1;
    }
    component = class_linker_descriptor(java_object_represented_class(args[2].l));
    fprintf(stderr, "Intent.<init> %s\n", component != NULL ? component : "?");
    return 0;
}

static int native_intent_to_string(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    char *encoded = NULL;
    const char *action = NULL;
    const char *component;
    char text[256];
    JavaObject *value;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "action", &stored);
    if (java_object_check(stored.l)) {
        encoded = java_string_utf8(stored.l);
        action = encoded != NULL ? encoded : "";
    }
    component = intent_component_name(args[0].l);
    if (action != NULL && action[0] != '\0' && component != NULL) {
        snprintf(text, sizeof(text), "Intent { act=%s cmp=%s }", action, component);
    } else if (action != NULL && action[0] != '\0') {
        snprintf(text, sizeof(text), "Intent { act=%s }", action);
    } else if (component != NULL) {
        snprintf(text, sizeof(text), "Intent { cmp=%s }", component);
    } else {
        snprintf(text, sizeof(text), "Intent { }");
    }
    free(encoded);
    value = native_new_string(rt, text);
    if (value == NULL) {
        return -1;
    }
    fprintf(stderr, "Intent.toString %s\n", text);
    result->l = value;
    return 0;
}

static int native_intent_get_data(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "data", &stored);
    result->l = java_object_check(stored.l) ? stored.l : NULL;
    fprintf(stderr, "Intent.getData %s\n", result->l != NULL ? "uri" : "null");
    return 0;
}

static int native_intent_get_type(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    char *encoded = NULL;
    const char *type = NULL;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "type", &stored);
    if (java_object_check(stored.l)) {
        encoded = java_string_utf8(stored.l);
        type = encoded != NULL ? encoded : "";
    }
    if (type == NULL || type[0] == '\0') {
        fprintf(stderr, "Intent.getType null\n");
        result->l = NULL;
        free(encoded);
        return 0;
    }
    result->l = native_new_string(rt, type);
    if (result->l == NULL) {
        free(encoded);
        return -1;
    }
    fprintf(stderr, "Intent.getType %s\n", type);
    free(encoded);
    return 0;
}

static int native_intent_set_data_and_type(Runtime *rt, const JValue *args, uint32_t argc,
                                           JValue *result)
{
    JValue stored;
    char *encoded = NULL;
    const char *type = NULL;

    (void)rt;
    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = java_object_check(args[1].l) ? args[1].l : NULL;
    if (java_object_set_field(args[0].l, NULL, "data", stored) != 0) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_check(args[2].l)) {
        encoded = java_string_utf8(args[2].l);
        type = encoded != NULL ? encoded : "";
        stored.l = args[2].l;
    }
    if (java_object_set_field(args[0].l, NULL, "type", stored) != 0) {
        free(encoded);
        return -1;
    }
    fprintf(stderr, "Intent.setDataAndType data=%s type=%s\n",
            java_object_check(args[1].l) ? "uri" : "null",
            type != NULL && type[0] != '\0' ? type : "null");
    result->l = args[0].l;
    free(encoded);
    return 0;
}

static int native_intent_get_action(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    char *encoded = NULL;
    const char *action = NULL;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "action", &stored);
    if (java_object_check(stored.l)) {
        encoded = java_string_utf8(stored.l);
        action = encoded != NULL ? encoded : "";
    }
    if (action == NULL || action[0] == '\0') {
        fprintf(stderr, "Intent.getAction null\n");
        result->l = NULL;
        free(encoded);
        return 0;
    }
    result->l = native_new_string(rt, action);
    if (result->l == NULL) {
        free(encoded);
        return -1;
    }
    fprintf(stderr, "Intent.getAction %s\n", action);
    free(encoded);
    return 0;
}

static int native_intent_set_action(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    char *encoded = NULL;
    const char *action = NULL;

    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_check(args[1].l)) {
        encoded = java_string_utf8(args[1].l);
        action = encoded != NULL ? encoded : "";
        stored.l = args[1].l;
    }
    if (java_object_set_field(args[0].l, NULL, "action", stored) != 0) {
        free(encoded);
        return -1;
    }
    fprintf(stderr, "Intent.setAction %s\n", action != NULL && action[0] != '\0' ? action : "null");
    result->l = args[0].l;
    free(encoded);
    return 0;
}

static int category_present(const char *list, const char *category)
{
    size_t length;
    const char *cursor;

    if (list == NULL || list[0] == '\0' || category == NULL) {
        return 0;
    }
    length = strlen(category);
    cursor = list;
    while (*cursor != '\0') {
        const char *end = strchr(cursor, '\n');
        size_t span = end != NULL ? (size_t)(end - cursor) : strlen(cursor);

        if (span == length && memcmp(cursor, category, length) == 0) {
            return 1;
        }
        if (end == NULL) {
            break;
        }
        cursor = end + 1;
    }
    return 0;
}

static int native_intent_add_category(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    char *encoded_category = NULL;
    char *encoded_existing = NULL;
    const char *category;
    const char *existing = "";
    char *joined = NULL;
    JavaObject *value;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l) ||
        !java_object_check(args[1].l)) {
        return -1;
    }
    encoded_category = java_string_utf8(args[1].l);
    category = encoded_category != NULL ? encoded_category : "";
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "categories", &stored);
    if (java_object_check(stored.l)) {
        encoded_existing = java_string_utf8(stored.l);
        existing = encoded_existing != NULL ? encoded_existing : "";
    }
    if (!category_present(existing, category)) {
        size_t existing_len = strlen(existing);
        size_t category_len = strlen(category);

        joined = malloc(existing_len + category_len + 2);
        if (joined == NULL) {
            free(encoded_category);
            free(encoded_existing);
            return -1;
        }
        if (existing_len == 0) {
            memcpy(joined, category, category_len + 1);
        } else {
            memcpy(joined, existing, existing_len);
            joined[existing_len] = '\n';
            memcpy(joined + existing_len + 1, category, category_len + 1);
        }
        value = native_new_string(rt, joined);
        free(joined);
        if (value == NULL) {
            free(encoded_category);
            free(encoded_existing);
            return -1;
        }
        memset(&stored, 0, sizeof(stored));
        stored.l = value;
        if (java_object_set_field(args[0].l, NULL, "categories", stored) != 0) {
            free(encoded_category);
            free(encoded_existing);
            return -1;
        }
    }
    fprintf(stderr, "Intent.addCategory %s\n", category);
    result->l = args[0].l;
    free(encoded_category);
    free(encoded_existing);
    return 0;
}

static int native_intent_set_flags(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = args[1].i;
    if (java_object_set_field(args[0].l, NULL, "flags", stored) != 0) {
        return -1;
    }
    fprintf(stderr, "Intent.setFlags %#x\n", (unsigned)args[1].i);
    result->l = args[0].l;
    return 0;
}

static int native_start_activity_if_needed(Runtime *rt, const JValue *args, uint32_t argc,
                                           JValue *result)
{
    const char *component;
    ArtMethod *on_create;
    JavaObject *activity;
    JValue call[2];
    JValue stored;

    if (argc < 3 || result == NULL || !java_object_check(args[0].l) ||
        !java_object_check(args[1].l)) {
        return -1;
    }
    component = intent_component_name(args[1].l);
    if (component == NULL) {
        return -1;
    }
    on_create = runtime_find_method(rt, component, "onCreate", "(Landroid/os/Bundle;)V");
    if (on_create == NULL) {
        fprintf(stderr, "startActivityIfNeeded %s missing onCreate\n", component);
        return -1;
    }
    if (runtime_initialize_class(rt, component) != 0) {
        fprintf(stderr, "startActivityIfNeeded failed to initialize %s\n", component);
        return -1;
    }
    activity = java_object_new(rt, component);
    if (activity == NULL) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = args[1].l;
    if (java_object_set_field(activity, NULL, "intent", stored) != 0 ||
        runtime_activity_set_application(rt, activity) != 0) {
        return -1;
    }
    memset(call, 0, sizeof(call));
    call[0].l = activity;
    fprintf(stderr, "startActivityIfNeeded %s request=%d\n", component, args[2].i);
    if (runtime_invoke(rt, on_create, call, NULL) != 0) {
        fprintf(stderr, "failed to run %s.onCreate\n", component);
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = 1;
    return 0;
}

static int native_intent_has_extra(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *key;

    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (java_object_check(args[1].l)) {
        encoded = java_string_utf8(args[1].l);
    }
    key = encoded != NULL ? encoded : "";
    memset(result, 0, sizeof(*result));
    fprintf(stderr, "Intent.hasExtra %s false\n", key);
    free(encoded);
    return 0;
}

static int native_get_layout_inflater(Runtime *rt, const JValue *args, uint32_t argc,
                                      JValue *result)
{
    JavaObject *activity;
    JavaObject *inflater;
    JValue stored;
    JValue context;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    activity = args[0].l;
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(activity, NULL, "layoutInflater", &stored);
    if (!java_object_check(stored.l)) {
        inflater = java_object_new(rt, "Landroid/view/LayoutInflater;");
        if (inflater == NULL) {
            return -1;
        }
        /* Bind Activity as Context so Factory2 / Theme see the right Context. */
        memset(&context, 0, sizeof(context));
        context.l = activity;
        if (java_object_set_field(inflater, "Landroid/view/LayoutInflater;", "mContext",
                                  context) != 0 &&
            java_object_set_field(inflater, NULL, "mContext", context) != 0) {
            fprintf(stderr, "getLayoutInflater: mContext set failed\n");
            return -1;
        }
        stored.l = inflater;
        if (java_object_set_field(activity, NULL, "layoutInflater", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "getLayoutInflater\n");
    result->l = stored.l;
    return 0;
}

static int native_window_add_flags(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "flags", &stored);
    stored.i |= args[1].i;
    if (java_object_set_field(args[0].l, NULL, "flags", stored) != 0) {
        return -1;
    }
    fprintf(stderr, "Window.addFlags %#x -> %#x\n", (unsigned)args[1].i, (unsigned)stored.i);
    return 0;
}

static int native_window_clear_flags(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "flags", &stored);
    stored.i &= ~args[1].i;
    if (java_object_set_field(args[0].l, NULL, "flags", stored) != 0) {
        return -1;
    }
    fprintf(stderr, "Window.clearFlags %#x -> %#x\n", (unsigned)args[1].i, (unsigned)stored.i);
    return 0;
}

static int native_window_get_attributes(Runtime *rt, const JValue *args, uint32_t argc,
                                        JValue *result)
{
    JavaObject *attributes;
    JValue stored;
    JValue cutout;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "attributes", &stored);
    if (!java_object_check(stored.l)) {
        attributes = java_object_new(rt, "Landroid/view/WindowManager$LayoutParams;");
        if (attributes == NULL) {
            return -1;
        }
        memset(&cutout, 0, sizeof(cutout));
        if (java_object_set_field(attributes, NULL, "layoutInDisplayCutoutMode", cutout) != 0) {
            return -1;
        }
        stored.l = attributes;
        if (java_object_set_field(args[0].l, NULL, "attributes", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "Window.getAttributes\n");
    result->l = stored.l;
    return 0;
}

static int native_window_set_status_bar_color(Runtime *rt, const JValue *args, uint32_t argc,
                                              JValue *result)
{
    JValue stored;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = args[1].i;
    if (java_object_set_field(args[0].l, NULL, "statusBarColor", stored) != 0) {
        return -1;
    }
    fprintf(stderr, "Window.setStatusBarColor %#x\n", (unsigned)args[1].i);
    return 0;
}

static int native_window_set_navigation_bar_color(Runtime *rt, const JValue *args, uint32_t argc,
                                                  JValue *result)
{
    JValue stored;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = args[1].i;
    if (java_object_set_field(args[0].l, NULL, "navigationBarColor", stored) != 0) {
        return -1;
    }
    fprintf(stderr, "Window.setNavigationBarColor %#x\n", (unsigned)args[1].i);
    return 0;
}

static int native_peek_decor_view(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "decor", &stored);
    result->l = java_object_check(stored.l) ? stored.l : NULL;
    fprintf(stderr, "Window.peekDecorView %s\n", result->l != NULL ? "view" : "null");
    return 0;
}

JavaObject *native_window_ensure_decor(Runtime *rt, JavaObject *window)
{
    JavaObject *decor;
    JavaObject *content;
    JValue stored;
    JValue id;

    if (rt == NULL || !java_object_check(window)) {
        return NULL;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(window, NULL, "decor", &stored);
    if (java_object_check(stored.l)) {
        return stored.l;
    }
    /*
     * PhoneWindow installs a content parent with android.R.id.content before
     * the app calls setContentView. AppCompat looks that id up, then reassigns
     * it onto ContentFrameLayout.
     */
    decor = java_object_new(rt, "Landroid/widget/FrameLayout;");
    content = java_object_new(rt, "Landroid/widget/FrameLayout;");
    if (decor == NULL || content == NULL) {
        return NULL;
    }
    memset(&id, 0, sizeof(id));
    id.i = 0x01020002;
    if (java_object_set_field(content, "Landroid/view/View;", "mID", id) != 0) {
        return NULL;
    }
    if (view_group_add_child(rt, decor, content) != 0) {
        return NULL;
    }
    stored.l = decor;
    if (java_object_set_field(window, NULL, "decor", stored) != 0) {
        return NULL;
    }
    stored.l = content;
    if (java_object_set_field(window, NULL, "contentParent", stored) != 0) {
        return NULL;
    }
    return decor;
}

static int native_get_decor_view(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *decor;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    decor = native_window_ensure_decor(rt, args[0].l);
    if (decor == NULL) {
        return -1;
    }
    fprintf(stderr, "Window.installDecor\n");
    result->l = decor;
    return 0;
}

static int native_get_shared_preferences(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    JavaObject *prefs;
    char *encoded = NULL;
    const char *name;

    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (java_object_check(args[1].l)) {
        encoded = java_string_utf8(args[1].l);
    }
    name = encoded != NULL ? encoded : "";
    prefs = java_object_new(rt, "Landroid/content/SharedPreferences;");
    if (prefs == NULL) {
        free(encoded);
        return -1;
    }
    java_string_set_value(rt, prefs, name);
    fprintf(stderr, "getSharedPreferences %s mode=%d\n", name, args[2].i);
    result->l = prefs;
    free(encoded);
    return 0;
}

static int native_prefs_get_int(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *key;

    (void)rt;
    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (java_object_check(args[1].l)) {
        encoded = java_string_utf8(args[1].l);
    }
    key = encoded != NULL ? encoded : "";
    result->i = args[2].i;
    fprintf(stderr, "SharedPreferences.getInt %s default=%d\n", key, result->i);
    free(encoded);
    return 0;
}

static int native_prefs_get_string(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded_key = NULL;
    char *encoded_fallback = NULL;
    const char *key;
    const char *fallback = NULL;

    (void)rt;
    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (java_object_check(args[1].l)) {
        encoded_key = java_string_utf8(args[1].l);
    }
    key = encoded_key != NULL ? encoded_key : "";
    if (java_object_check(args[2].l)) {
        encoded_fallback = java_string_utf8(args[2].l);
        fallback = encoded_fallback != NULL ? encoded_fallback : "";
    }
    fprintf(stderr, "SharedPreferences.getString %s default=%s\n", key != NULL ? key : "?",
            fallback != NULL ? fallback : "null");
    result->l = args[2].l;
    free(encoded_key);
    free(encoded_fallback);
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

static int native_get_package_name(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *package;
    JavaObject *name;

    if (argc < 1 || result == NULL) {
        return -1;
    }
    package = apk_package_name(native_activity_apk());
    if (package == NULL || package[0] == '\0') {
        return -1;
    }
    name = native_new_string(rt, package);
    if (name == NULL) {
        return -1;
    }
    fprintf(stderr, "getPackageName %s\n", package);
    result->l = name;
    return 0;
}

static int native_get_resources(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *resources;
    JValue stored;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "resources", &stored);
    if (!java_object_check(stored.l)) {
        resources = java_object_new(rt, "Landroid/content/res/Resources;");
        if (resources == NULL) {
            return -1;
        }
        stored.l = resources;
        if (java_object_set_field(args[0].l, NULL, "resources", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "getResources\n");
    result->l = stored.l;
    return 0;
}

static int native_view_get_resources(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    int status;

    status = native_get_resources(rt, args, argc, result);
    if (status == 0) {
        fprintf(stderr, "View.getResources\n");
    }
    return status;
}

static int native_resources_get_configuration(Runtime *rt, const JValue *args, uint32_t argc,
                                              JValue *result)
{
    JavaObject *configuration;
    JValue stored;
    JValue ui_mode;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "configuration", &stored);
    if (!java_object_check(stored.l)) {
        configuration = java_object_new(rt, "Landroid/content/res/Configuration;");
        if (configuration == NULL) {
            return -1;
        }
        memset(&ui_mode, 0, sizeof(ui_mode));
        ui_mode.i = 0x11;
        if (java_object_set_field(configuration, NULL, "uiMode", ui_mode) != 0) {
            return -1;
        }
        stored.l = configuration;
        if (java_object_set_field(args[0].l, NULL, "configuration", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "Resources.getConfiguration\n");
    result->l = stored.l;
    return 0;
}

static int native_resources_get_string(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *text;
    JavaObject *value;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    text = runtime_resource_string(rt, (uint32_t)args[1].i);
    fprintf(stderr, "Resources.getString %#x -> %s\n", (unsigned)args[1].i,
            text != NULL ? text : "(missing)");
    if (text == NULL) {
        result->l = NULL;
        return 0;
    }
    value = native_new_string(rt, text);
    if (value == NULL) {
        return -1;
    }
    result->l = value;
    return 0;
}

static int fill_typed_value(Runtime *rt, JavaObject *out, uint8_t value_type, uint32_t data,
                            uint32_t resource_id)
{
    JValue stored;
    const char *text;

    if (!java_object_check(out)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = value_type;
    if (java_object_set_field(out, "Landroid/util/TypedValue;", "type", stored) != 0) {
        return -1;
    }
    stored.i = (int32_t)data;
    if (java_object_set_field(out, "Landroid/util/TypedValue;", "data", stored) != 0) {
        return -1;
    }
    stored.i = (int32_t)resource_id;
    if (java_object_set_field(out, "Landroid/util/TypedValue;", "resourceId", stored) != 0) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (value_type == 0x03) {
        text = runtime_resource_string(rt, resource_id);
        if (text != NULL) {
            stored.l = native_new_string(rt, text);
            if (stored.l == NULL) {
                return -1;
            }
        }
    }
    if (java_object_set_field(out, "Landroid/util/TypedValue;", "string", stored) != 0) {
        return -1;
    }
    return 0;
}

static int native_resources_get_apk_value(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    uint8_t value_type = 0;
    uint32_t data = 0;

    if (argc < 3 || result == NULL || !java_object_check(args[2].l)) {
        return -1;
    }
    if (runtime_resource_value(rt, (uint32_t)args[1].i, &value_type, &data) != 0) {
        result->i = 0;
        return 0;
    }
    if (fill_typed_value(rt, args[2].l, value_type, data, (uint32_t)args[1].i) != 0) {
        return -1;
    }
    result->i = 1;
    return 0;
}

static int native_log_println(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *tag = NULL;
    char *msg = NULL;

    (void)rt;
    if (argc < 2 || result == NULL) {
        return -1;
    }
    if (java_object_check(args[0].l)) {
        tag = java_string_utf8(args[0].l);
    }
    if (java_object_check(args[1].l)) {
        msg = java_string_utf8(args[1].l);
    }
    fprintf(stderr, "%s: %s\n", tag != NULL ? tag : "Log", msg != NULL ? msg : "");
    free(tag);
    free(msg);
    result->i = 0;
    return 0;
}

/* Resolve resource id to Res_value, following one reference hop. */
static int resources_lookup_value(Runtime *rt, uint32_t res_id, uint8_t *value_type, uint32_t *data)
{
    if (runtime_resource_value(rt, res_id, value_type, data) != 0) {
        return -1;
    }
    if (*value_type == 0x01) {
        uint8_t inner_type = 0;
        uint32_t inner = 0;

        if (runtime_resource_value(rt, *data, &inner_type, &inner) != 0) {
            return -1;
        }
        *value_type = inner_type;
        *data = inner;
    }
    return 0;
}

/* Res_value TYPE_DIMENSION complex → float (density 1; matches TypedValue.complexToFloat). */
static float resources_complex_to_float(uint32_t data)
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

static int32_t resources_complex_to_px(uint32_t data)
{
    float value = resources_complex_to_float(data);

    if (value > 0.0f && value < 1.0f) {
        return 1;
    }
    return (int32_t)value;
}

/* Resolve @color / color resource id to ARGB (same Res_value path as inflate). */
static int native_resources_get_color(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    uint8_t value_type = 0;
    uint32_t data = 0;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (resources_lookup_value(rt, (uint32_t)args[1].i, &value_type, &data) != 0) {
        fprintf(stderr, "Resources.getColor %#x missing\n", (unsigned)args[1].i);
        return -1;
    }
    fprintf(stderr, "Resources.getColor %#x -> type=%#x data=%#x\n", (unsigned)args[1].i,
            value_type, (unsigned)data);
    memset(result, 0, sizeof(*result));
    result->i = (int32_t)data;
    return 0;
}

static int native_resources_get_dimension(Runtime *rt, const JValue *args, uint32_t argc,
                                         JValue *result)
{
    uint8_t value_type = 0;
    uint32_t data = 0;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (resources_lookup_value(rt, (uint32_t)args[1].i, &value_type, &data) != 0) {
        fprintf(stderr, "Resources.getDimension %#x missing\n", (unsigned)args[1].i);
        return -1;
    }
    memset(result, 0, sizeof(*result));
    if (value_type == 0x05) {
        result->f = resources_complex_to_float(data);
    } else if (value_type == 0x04) {
        union {
            uint32_t u;
            float f;
        } bits;
        bits.u = data;
        result->f = bits.f;
    } else {
        result->f = (float)(int32_t)data;
    }
    fprintf(stderr, "Resources.getDimension %#x -> %g (type=%#x)\n", (unsigned)args[1].i,
            (double)result->f, value_type);
    return 0;
}

static int native_resources_get_dimension_pixel_size(Runtime *rt, const JValue *args, uint32_t argc,
                                                    JValue *result)
{
    uint8_t value_type = 0;
    uint32_t data = 0;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (resources_lookup_value(rt, (uint32_t)args[1].i, &value_type, &data) != 0) {
        fprintf(stderr, "Resources.getDimensionPixelSize %#x missing\n", (unsigned)args[1].i);
        return -1;
    }
    memset(result, 0, sizeof(*result));
    if (value_type == 0x05) {
        result->i = resources_complex_to_px(data);
    } else if (value_type == 0x04) {
        union {
            uint32_t u;
            float f;
        } bits;
        bits.u = data;
        if (bits.f > 0.0f && bits.f < 1.0f) {
            result->i = 1;
        } else {
            result->i = (int32_t)bits.f;
        }
    } else {
        result->i = (int32_t)data;
    }
    fprintf(stderr, "Resources.getDimensionPixelSize %#x -> %d (type=%#x)\n",
            (unsigned)args[1].i, result->i, value_type);
    return 0;
}

static int native_context_get_string(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *text;
    JavaObject *value;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    text = runtime_resource_string(rt, (uint32_t)args[1].i);
    fprintf(stderr, "Context.getString %#x -> %s\n", (unsigned)args[1].i,
            text != NULL ? text : "(missing)");
    if (text == NULL) {
        return -1;
    }
    value = native_new_string(rt, text);
    if (value == NULL) {
        return -1;
    }
    result->l = value;
    return 0;
}

static int native_get_theme(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *theme;
    JValue stored;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "theme", &stored);
    if (!java_object_check(stored.l)) {
        theme = java_object_new(rt, "Landroid/content/res/Resources$Theme;");
        if (theme == NULL) {
            return -1;
        }
        stored.l = theme;
        if (java_object_set_field(args[0].l, NULL, "theme", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "getTheme\n");
    result->l = stored.l;
    return 0;
}

static int native_set_theme(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = args[1].i;
    if (java_object_set_field(args[0].l, NULL, "themeId", stored) != 0) {
        return -1;
    }
    fprintf(stderr, "setTheme %#x\n", (unsigned)args[1].i);
    return 0;
}

/* APK style bag only. Parent walking and framework bags are Java-owned. */
static int native_theme_lookup_apk_style_attr(Runtime *rt, const JValue *args, uint32_t argc,
                                              JValue *result)
{
    uint32_t parent = 0;
    const ResourceStyleEntry *entries = NULL;
    size_t count = 0;
    size_t i;
    uint32_t style_id;
    uint32_t attr_id;

    if (argc < 4 || result == NULL || !java_object_check(args[3].l)) {
        return -1;
    }
    style_id = (uint32_t)args[1].i;
    attr_id = (uint32_t)args[2].i;
    if (runtime_resource_style(rt, style_id, &parent, &entries, &count) != 0) {
        result->i = 0;
        return 0;
    }
    for (i = 0; i < count; i++) {
        if (entries[i].attr_id == attr_id) {
            if (fill_typed_value(rt, args[3].l, entries[i].value_type, entries[i].data, style_id) !=
                0) {
                return -1;
            }
            result->i = 1;
            return 0;
        }
    }
    result->i = 0;
    return 0;
}

static int native_theme_get_apk_style_parent(Runtime *rt, const JValue *args, uint32_t argc,
                                             JValue *result)
{
    uint32_t parent = 0;
    const ResourceStyleEntry *entries = NULL;
    size_t count = 0;

    if (argc < 2 || result == NULL) {
        return -1;
    }
    if (runtime_resource_style(rt, (uint32_t)args[1].i, &parent, &entries, &count) != 0) {
        result->i = -1;
        return 0;
    }
    result->i = (int32_t)parent;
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
    native_views_reset();
    content_open = 0;
    current_activity = NULL;
}

JavaObject *native_activity_current(void)
{
    return current_activity;
}

int native_activity_content_open(void)
{
    return content_open;
}

void native_activity_clear(void)
{
    current_apk = NULL;
    current_rt = NULL;
    current_activity = NULL;
}

static int native_set_title(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *text;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[1].l)) {
        return -1;
    }
    encoded = java_string_utf8(args[1].l);
    text = encoded != NULL ? encoded : "";
    platform_set_title(text);
    fprintf(stderr, "Activity.setTitle %s\n", text);
    free(encoded);
    return 0;
}

static int native_activity_finish(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)args;
    (void)argc;
    (void)result;
    /* Defer window close until toast (if any) has finished showing. */
    platform_request_finish();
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
    platform_set_title(text);
    fprintf(stderr, "Activity.setTitle %#x %s\n", (unsigned)args[1].i, text);
    return 0;
}

int native_register_activity(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Landroid/app/Activity;", "<init>", "()V", native_return_void},
        {"Landroid/util/TypedValue;", "<init>", "()V", native_typed_value_init},
        {"Landroid/app/Activity;", "onCreate", "(Landroid/os/Bundle;)V", native_return_void},
        {"Landroid/app/Activity;", "requestWindowFeature", "(I)Z", native_request_window_feature},
        {"Landroid/app/Activity;", "getWindow", "()Landroid/view/Window;", native_get_window},
        {"Landroid/app/Activity;", "getIntent", "()Landroid/content/Intent;", native_get_intent},
        {"Landroid/content/Intent;", "<init>", "(Landroid/content/Context;Ljava/lang/Class;)V",
         native_intent_init_class},
        {"Landroid/content/Intent;", "toString", "()Ljava/lang/String;", native_intent_to_string},
        {"Landroid/content/Intent;", "getData", "()Landroid/net/Uri;", native_intent_get_data},
        {"Landroid/content/Intent;", "getType", "()Ljava/lang/String;", native_intent_get_type},
        {"Landroid/content/Intent;", "setDataAndType",
         "(Landroid/net/Uri;Ljava/lang/String;)Landroid/content/Intent;",
         native_intent_set_data_and_type},
        {"Landroid/content/Intent;", "getAction", "()Ljava/lang/String;", native_intent_get_action},
        {"Landroid/content/Intent;", "setAction", "(Ljava/lang/String;)Landroid/content/Intent;",
         native_intent_set_action},
        {"Landroid/content/Intent;", "addCategory", "(Ljava/lang/String;)Landroid/content/Intent;",
         native_intent_add_category},
        {"Landroid/content/Intent;", "setFlags", "(I)Landroid/content/Intent;",
         native_intent_set_flags},
        {"Landroid/content/Intent;", "hasExtra", "(Ljava/lang/String;)Z", native_intent_has_extra},
        {"Landroid/app/Activity;", "getLayoutInflater", "()Landroid/view/LayoutInflater;",
         native_get_layout_inflater},
        {"Landroid/view/Window;", "addFlags", "(I)V", native_window_add_flags},
        {"Landroid/view/Window;", "clearFlags", "(I)V", native_window_clear_flags},
        {"Landroid/view/Window;", "getAttributes", "()Landroid/view/WindowManager$LayoutParams;",
         native_window_get_attributes},
        {"Landroid/view/Window;", "setStatusBarColor", "(I)V", native_window_set_status_bar_color},
        {"Landroid/view/Window;", "setNavigationBarColor", "(I)V",
         native_window_set_navigation_bar_color},
        {"Landroid/view/Window;", "peekDecorView", "()Landroid/view/View;", native_peek_decor_view},
        {"Landroid/view/Window;", "installDecor", "()Landroid/view/View;", native_get_decor_view},
        {"Landroid/view/Window;", "getDecorView", "()Landroid/view/View;", native_get_decor_view},
        {"Landroid/app/Activity;", "finish", "()V", native_activity_finish},
        {"Landroid/app/Activity;", "setTitle", "(Ljava/lang/CharSequence;)V", native_set_title},
        {"Landroid/app/Activity;", "setTitle", "(I)V", native_set_title_resource},
        {"Landroid/app/Activity;", "startActivityIfNeeded", "(Landroid/content/Intent;I)Z",
         native_start_activity_if_needed},
        {"Landroid/content/Context;", "getApplicationContext", "()Landroid/content/Context;",
         native_get_application_context},
        {"Landroid/content/Context;", "getPackageName", "()Ljava/lang/String;",
         native_get_package_name},
        {"Landroid/content/Context;", "getResources", "()Landroid/content/res/Resources;",
         native_get_resources},
        {"Landroid/view/View;", "getResources", "()Landroid/content/res/Resources;",
         native_view_get_resources},
        {"Landroid/content/res/Resources;", "getString", "(I)Ljava/lang/String;",
         native_resources_get_string},
        {"Landroid/content/res/Resources;", "getColor", "(I)I", native_resources_get_color},
        {"Landroid/content/res/Resources;", "getDimension", "(I)F", native_resources_get_dimension},
        {"Landroid/content/res/Resources;", "getDimensionPixelSize", "(I)I",
         native_resources_get_dimension_pixel_size},
        {"Landroid/content/res/Resources;", "getApkValue", "(ILandroid/util/TypedValue;)Z",
         native_resources_get_apk_value},
        {"Landroid/util/Log;", "println", "(Ljava/lang/String;Ljava/lang/String;)I",
         native_log_println},
        {"Landroid/content/Context;", "getString", "(I)Ljava/lang/String;",
         native_context_get_string},
        {"Landroid/content/res/Resources;", "getConfiguration",
         "()Landroid/content/res/Configuration;", native_resources_get_configuration},
        {"Landroid/content/res/Resources$Theme;", "lookupApkStyleAttr",
         "(IILandroid/util/TypedValue;)Z", native_theme_lookup_apk_style_attr},
        {"Landroid/content/res/Resources$Theme;", "getApkStyleParent", "(I)I",
         native_theme_get_apk_style_parent},
        {"Landroid/content/Context;", "getSharedPreferences",
         "(Ljava/lang/String;I)Landroid/content/SharedPreferences;", native_get_shared_preferences},
        {"Landroid/content/SharedPreferences;", "getInt", "(Ljava/lang/String;I)I",
         native_prefs_get_int},
        {"Landroid/content/SharedPreferences;", "getString",
         "(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;", native_prefs_get_string},
    };

    if (native_bind(rt, rows, sizeof(rows) / sizeof(rows[0])) != 0 ||
        native_register_inflate(rt) != 0 || native_register_content(rt) != 0) {
        return -1;
    }
    return 0;
}
