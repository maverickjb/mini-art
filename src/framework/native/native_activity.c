#include "native_internal.h"
#include "native_activity_internal.h"
#include "ui.h"

#include <stdio.h>
#include <string.h>

static const Apk *current_apk;
static Runtime *current_rt;
static int content_open;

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

static int native_peek_decor_view(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, "decor", &stored);
    result->l = java_object_check(stored.l) ? stored.l : NULL;
    fprintf(stderr, "Window.peekDecorView %s\n", result->l != NULL ? "view" : "null");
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

static int native_prefs_get_string(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *key;
    const char *fallback;

    (void)rt;
    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    key = native_arg_text(args, 1);
    fallback = java_object_check(args[2].l) ? java_object_text(args[2].l) : NULL;
    fprintf(stderr, "SharedPreferences.getString %s default=%s\n", key != NULL ? key : "?",
            fallback != NULL ? fallback : "null");
    result->l = args[2].l;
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
    java_object_get_field(args[0].l, "resources", &stored);
    if (!java_object_check(stored.l)) {
        resources = java_object_new(rt, "Landroid/content/res/Resources;");
        if (resources == NULL) {
            return -1;
        }
        stored.l = resources;
        if (java_object_set_field(args[0].l, "resources", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "getResources\n");
    result->l = stored.l;
    return 0;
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
    java_object_get_field(args[0].l, "configuration", &stored);
    if (!java_object_check(stored.l)) {
        configuration = java_object_new(rt, "Landroid/content/res/Configuration;");
        if (configuration == NULL) {
            return -1;
        }
        memset(&ui_mode, 0, sizeof(ui_mode));
        ui_mode.i = 0x11;
        if (java_object_set_field(configuration, "uiMode", ui_mode) != 0) {
            return -1;
        }
        stored.l = configuration;
        if (java_object_set_field(args[0].l, "configuration", stored) != 0) {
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
    java_object_get_field(args[0].l, "theme", &stored);
    if (!java_object_check(stored.l)) {
        theme = java_object_new(rt, "Landroid/content/res/Resources$Theme;");
        if (theme == NULL) {
            return -1;
        }
        stored.l = theme;
        if (java_object_set_field(args[0].l, "theme", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "getTheme\n");
    result->l = stored.l;
    return 0;
}

static int native_resolve_attribute(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    if (argc < 4 || result == NULL || !java_object_check(args[0].l) ||
        !java_object_check(args[2].l)) {
        return -1;
    }
    fprintf(stderr, "Theme.resolveAttribute %#x resolveRefs=%d\n", (unsigned)args[1].i, args[3].i);
    result->i = 0;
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

int native_register_activity(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Landroid/app/Activity;", "<init>", "()V", native_return_void},
        {"Landroid/util/TypedValue;", "<init>", "()V", native_typed_value_init},
        {"Landroid/app/Activity;", "onCreate", "(Landroid/os/Bundle;)V", native_return_void},
        {"Landroid/app/Activity;", "requestWindowFeature", "(I)Z", native_request_window_feature},
        {"Landroid/app/Activity;", "getWindow", "()Landroid/view/Window;", native_get_window},
        {"Landroid/app/Activity;", "getLayoutInflater", "()Landroid/view/LayoutInflater;",
         native_get_layout_inflater},
        {"Landroid/view/Window;", "addFlags", "(I)V", native_window_add_flags},
        {"Landroid/view/Window;", "peekDecorView", "()Landroid/view/View;", native_peek_decor_view},
        {"Landroid/app/Activity;", "finish", "()V", native_return_void},
        {"Landroid/app/Activity;", "setTitle", "(Ljava/lang/CharSequence;)V", native_set_title},
        {"Landroid/app/Activity;", "setTitle", "(I)V", native_set_title_resource},
        {"Landroidx/appcompat/app/AppCompatActivity;", "<init>", "()V", native_return_void},
        {"Landroidx/appcompat/app/AppCompatActivity;", "onCreate", "(Landroid/os/Bundle;)V",
         native_return_void},
        {"Landroidx/appcompat/app/AppCompatActivity;", "getLayoutInflater",
         "()Landroid/view/LayoutInflater;", native_get_layout_inflater},
        {"Landroidx/appcompat/app/AppCompatActivity;", "setTitle", "(Ljava/lang/CharSequence;)V",
         native_set_title},
        {"Landroidx/appcompat/app/AppCompatActivity;", "setTitle", "(I)V", native_set_title_resource},
        {"Landroid/content/Context;", "getApplicationContext", "()Landroid/content/Context;",
         native_get_application_context},
        {"Landroid/content/Context;", "getPackageName", "()Ljava/lang/String;",
         native_get_package_name},
        {"Landroid/content/Context;", "getResources", "()Landroid/content/res/Resources;",
         native_get_resources},
        {"Landroid/content/res/Resources;", "getString", "(I)Ljava/lang/String;",
         native_resources_get_string},
        {"Landroid/content/res/Resources;", "getConfiguration",
         "()Landroid/content/res/Configuration;", native_resources_get_configuration},
        {"Landroid/content/Context;", "getTheme", "()Landroid/content/res/Resources$Theme;",
         native_get_theme},
        {"Landroid/content/res/Resources$Theme;", "resolveAttribute",
         "(ILandroid/util/TypedValue;Z)Z", native_resolve_attribute},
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
