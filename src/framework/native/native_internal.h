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

int native_register_platform(Runtime *rt);
int native_register_random(Runtime *rt);
int native_register_system(Runtime *rt);
int native_register_thread(Runtime *rt);
int native_register_activity(Runtime *rt);
int native_register_widget(Runtime *rt);
int native_register_media(Runtime *rt);
int native_register_string(Runtime *rt);
int native_register_math(Runtime *rt);

/* Current Platform Native implementations. Registration lives in native_platform.c. */
int native_current_time_millis(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_nano_time(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_uptime_millis(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_thread_start(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_thread_join(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_thread_sleep(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_current_thread(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_log_println(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_math_sin(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_math_cos(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_math_tan(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_math_sqrt(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_math_log(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_math_log10(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_math_pow(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_math_hypot(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_toast_show(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_surface_holder_lock_canvas(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_surface_holder_unlock_canvas(Runtime *rt, const JValue *args, uint32_t argc,
                                        JValue *result);
int native_canvas_draw_rect(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_canvas_draw_round_rect(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_canvas_draw_line(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_canvas_draw_text(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_paint_measure_text(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_paint_measure_text_height(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_paint_get_font_metrics(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_view_invalidate(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_view_root_dispatch_mirror(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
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
