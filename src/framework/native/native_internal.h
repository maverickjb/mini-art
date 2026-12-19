#ifndef MINI_ART_NATIVE_INTERNAL_H
#define MINI_ART_NATIVE_INTERNAL_H

#include "framework.h"
#include "java_object.h"

#include <stddef.h>

struct NativeBinding {
    const char *class_desc;
    const char *name;
    const char *proto;
    ArtNativeFn fn;
};

int native_bind(Runtime *rt, const struct NativeBinding *rows, size_t count);
int native_return_void(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);

JavaObject *native_new_string(Runtime *rt, const char *text);

int native_register_random(Runtime *rt);
int native_register_system(Runtime *rt);
int native_register_thread(Runtime *rt);
int native_register_activity(Runtime *rt);
int native_register_widget(Runtime *rt);
int native_register_media(Runtime *rt);
int native_register_string(Runtime *rt);
int native_register_math(Runtime *rt);
const Apk *native_activity_apk(void);
JavaObject *native_activity_current(void);
int view_group_attach(Runtime *rt, JavaObject *parent, JavaObject *view, int attach,
                      JavaObject **out);
int view_group_add_child(Runtime *rt, JavaObject *parent, JavaObject *child);
int view_group_remove_all_views(Runtime *rt, JavaObject *parent);
JavaObject *view_find_by_id(Runtime *rt, JavaObject *view, int32_t id);
/* Live View hierarchy is Java-only (ViewGroup.mChildren). These invoke DEX. */
int view_group_child_count(Runtime *rt, JavaObject *parent, int32_t *out);
JavaObject *view_group_child_at(Runtime *rt, JavaObject *parent, int32_t index);
/* PhoneWindow-shaped decor: FrameLayout root + content child id android.R.id.content. */
JavaObject *native_window_ensure_decor(Runtime *rt, JavaObject *window);

#endif
