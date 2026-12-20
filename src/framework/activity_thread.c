#include "framework.h"
#include "java_object.h"
#include "native/native_activity_internal.h"
#include "platform_view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int class_descriptor(const char *dotted, char *out, size_t cap)
{
    size_t i;
    size_t len = strlen(dotted);

    if (len + 3 > cap) {
        return -1;
    }
    out[0] = 'L';
    for (i = 0; i < len; i++) {
        out[i + 1] = dotted[i] == '.' ? '/' : dotted[i];
    }
    out[len + 1] = ';';
    out[len + 2] = '\0';
    return 0;
}

static const char *lookup_string(void *cookie, uint32_t res_id)
{
    return resource_table_string(cookie, res_id);
}

static int lookup_value(void *cookie, uint32_t res_id, uint8_t *value_type, uint32_t *data)
{
    return resource_table_value(cookie, res_id, value_type, data);
}

static int lookup_style(void *cookie, uint32_t style_id, uint32_t *parent,
                        const ResourceStyleEntry **entries, size_t *count)
{
    return resource_table_style(cookie, style_id, parent, entries, count);
}

int activity_thread_launch(Runtime *rt, LoadedApk *loaded)
{
    const char *launcher;
    const Apk *apk;
    uint8_t *arsc = NULL;
    size_t arsc_size = 0;
    ResourceTable *table = NULL;
    size_t dex_count;
    size_t i;
    char descriptor[512];
    ArtMethod *init;
    ArtMethod *on_create;
    JValue args[2];
    void *activity;
    int rc = -1;

    if (rt == NULL || loaded == NULL) {
        return -1;
    }
    launcher = loaded_apk_launcher(loaded);
    if (launcher == NULL) {
        fprintf(stderr, "no launcher activity in manifest\n");
        return -1;
    }
    apk = loaded_apk_apk(loaded);
    if (apk == NULL) {
        return -1;
    }

    fprintf(stderr, "load resources.arsc\n");
    if (apk_read_entry(apk, "resources.arsc", &arsc, &arsc_size) == 0) {
        table = resource_table_open(arsc, arsc_size);
        if (table == NULL) {
            fprintf(stderr, "failed to read resources.arsc\n");
            goto out;
        }
        runtime_set_resource_string(rt, lookup_string, table);
        runtime_set_resource_value(rt, lookup_value, table);
        runtime_set_resource_style(rt, lookup_style, table);
    }

    dex_count = apk_dex_count(apk);
    if (dex_count == 0) {
        fprintf(stderr, "apk has no classes.dex\n");
        goto out;
    }
    for (i = 0; i < dex_count; i++) {
        uint8_t *bytes = NULL;
        size_t size = 0;
        int loaded_dex;
        char dex_name[32];
        if (i == 0) {
            snprintf(dex_name, sizeof(dex_name), "classes.dex");
        } else {
            snprintf(dex_name, sizeof(dex_name), "classes%zu.dex", i + 1);
        }
        fprintf(stderr, "load %s\n", dex_name);
        if (apk_read_dex(apk, i, &bytes, &size) != 0) {
            fprintf(stderr, "failed to read dex %zu\n", i);
            goto out;
        }
        loaded_dex = runtime_load_dex(rt, bytes, size);
        free(bytes);
        if (loaded_dex != 0) {
            fprintf(stderr, "failed to load dex %zu\n", i);
            goto out;
        }
    }

    if (native_register_framework(rt) != 0 ||
        class_descriptor(launcher, descriptor, sizeof(descriptor)) != 0) {
        goto out;
    }
    on_create = runtime_find_method(rt, descriptor, "onCreate", "(Landroid/os/Bundle;)V");
    if (on_create == NULL) {
        fprintf(stderr, "failed to find %s.onCreate\n", launcher);
        goto out;
    }
    native_activity_prepare(apk, rt);
    if (runtime_start_application(rt) != 0) {
        fprintf(stderr, "failed to start Application\n");
        goto out;
    }
    if (runtime_initialize_class(rt, descriptor) != 0) {
        fprintf(stderr, "failed to initialize %s\n", launcher);
        goto out;
    }
    activity = java_object_new(rt, descriptor);
    if (activity == NULL) {
        goto out;
    }
    init = runtime_find_method(rt, descriptor, "<init>", "()V");
    if (init == NULL) {
        fprintf(stderr, "failed to find %s.<init>\n", launcher);
        goto out;
    }
    memset(args, 0, sizeof(args));
    args[0].l = activity;
    if (runtime_invoke(rt, init, args, NULL) != 0) {
        fprintf(stderr, "failed to run %s.<init>\n", launcher);
        goto out;
    }
    {
        uint32_t theme = apk_activity_theme(apk);
        ArtMethod *set_theme;

        fprintf(stderr, "activity theme %#x\n", theme);
        if (theme != 0) {
            set_theme = runtime_resolve_virtual(rt, descriptor, "setTheme", "(I)V");
            if (set_theme != NULL) {
                memset(args, 0, sizeof(args));
                args[0].l = activity;
                args[1].i = (int32_t)theme;
                if (runtime_invoke(rt, set_theme, args, NULL) != 0) {
                    fprintf(stderr, "failed to apply activity theme\n");
                    goto out;
                }
            }
        }
    }
    if (runtime_activity_set_application(rt, activity) != 0) {
        fprintf(stderr, "failed to set Application on %s\n", launcher);
        goto out;
    }
    fprintf(stderr, "call %s->onCreate(Landroid/os/Bundle;)V\n", descriptor);
    memset(args, 0, sizeof(args));
    args[0].l = activity;
    if (runtime_invoke(rt, on_create, args, NULL) != 0) {
        fprintf(stderr, "failed to run %s.onCreate\n", launcher);
        goto out;
    }
    rc = 0;
    /*
     * AppCompat setContentView adds the activity view after Window.setContentView
     * has already mirrored the sub-decor. Rebind the live Java tree.
     */
    {
        JValue content;

        memset(&content, 0, sizeof(content));
        if (java_object_get_field(activity, NULL, "mContentView", &content) == 0 &&
            java_object_check(content.l)) {
            PlatformView screen = platform_content_root();
            if (screen != NULL) {
                native_views_reset();
                native_apply_window_background(rt, activity, screen);
                platform_sync_tree(rt, screen, content.l);
                native_layout_content(rt, content.l);
            }
        }
    }
    /* Content view or toast-only apps (e.g. Hello) both need the UI loop. */
    if (native_activity_content_open() || platform_display_is_open()) {
        platform_run();
    }

out:
    native_activity_clear();
    runtime_set_resource_string(rt, NULL, NULL);
    resource_table_close(table);
    free(arsc);
    return rc;
}
