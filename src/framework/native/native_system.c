#include "class_linker.h"
#include "native_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static int native_current_time_millis(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    struct timespec ts;

    (void)rt;
    (void)args;
    (void)argc;
    if (result == NULL || clock_gettime(CLOCK_REALTIME, &ts) != 0) {
        return -1;
    }
    result->j = (int64_t)ts.tv_sec * 1000 + (int64_t)ts.tv_nsec / 1000000;
    fprintf(stderr, "System.currentTimeMillis %lld\n", (long long)result->j);
    return 0;
}

static int native_nano_time(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    struct timespec ts;

    (void)rt;
    (void)args;
    (void)argc;
    if (result == NULL || clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return -1;
    }
    result->j = (int64_t)ts.tv_sec * 1000000000LL + (int64_t)ts.tv_nsec;
    return 0;
}

static int native_uptime_millis(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    struct timespec ts;

    (void)rt;
    (void)args;
    (void)argc;
    if (result == NULL || clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return -1;
    }
    result->j = (int64_t)ts.tv_sec * 1000 + (int64_t)ts.tv_nsec / 1000000;
    fprintf(stderr, "SystemClock.uptimeMillis %lld\n", (long long)result->j);
    return 0;
}

static int native_weak_reference_get(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "referent", &stored);
    memset(result, 0, sizeof(*result));
    result->l = stored.l;
    fprintf(stderr, "WeakReference.get %s\n",
            java_object_check(stored.l) ? java_object_class(stored.l) : "null");
    return 0;
}

static int native_system_arraycopy(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *src;
    JavaObject *dst;
    int32_t src_pos;
    int32_t dst_pos;
    int32_t length;
    int32_t src_len = 0;
    int32_t dst_len = 0;
    int src_width = 0;
    int dst_width = 0;
    void *src_data = NULL;
    void *dst_data = NULL;

    (void)rt;
    (void)result;
    if (argc < 5 || !java_object_check(args[0].l) || !java_object_check(args[2].l)) {
        return -1;
    }
    src = args[0].l;
    dst = args[2].l;
    src_pos = args[1].i;
    dst_pos = args[3].i;
    length = args[4].i;
    if (src_pos < 0 || dst_pos < 0 || length < 0 ||
        java_object_array_data(src, &src_len, &src_width, &src_data) != 0 ||
        java_object_array_data(dst, &dst_len, &dst_width, &dst_data) != 0 || src_width != dst_width ||
        (int64_t)src_pos + length > src_len || (int64_t)dst_pos + length > dst_len) {
        return -1;
    }
    if (length > 0) {
        memmove((char *)dst_data + (size_t)dst_pos * (size_t)dst_width,
                (char *)src_data + (size_t)src_pos * (size_t)src_width,
                (size_t)length * (size_t)src_width);
    }
    fprintf(stderr, "System.arraycopy %d\n", length);
    return 0;
}

static int native_array_new_instance(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    ArtClass *component;
    const char *component_desc;
    char array_desc[512];
    JavaObject *array;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l) || args[1].i < 0) {
        return -1;
    }
    component = java_object_represented_class(args[0].l);
    component_desc = class_linker_descriptor(component);
    if (component_desc == NULL) {
        return -1;
    }
    if (component_desc[0] == '[') {
        if (snprintf(array_desc, sizeof(array_desc), "[%s", component_desc) >= (int)sizeof(array_desc)) {
            return -1;
        }
    } else if (component_desc[0] == 'L') {
        if (snprintf(array_desc, sizeof(array_desc), "[%s", component_desc) >= (int)sizeof(array_desc)) {
            return -1;
        }
    } else {
        if (snprintf(array_desc, sizeof(array_desc), "[%s", component_desc) >= (int)sizeof(array_desc)) {
            return -1;
        }
    }
    array = java_object_new_array(rt, array_desc, args[1].i);
    if (array == NULL) {
        return -1;
    }
    result->l = array;
    return 0;
}

static int native_vmstack_get_calling_class_loader(Runtime *rt, const JValue *args, uint32_t argc,
                                                    JValue *result)
{
    (void)rt;
    (void)args;
    (void)argc;
    if (result == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    fprintf(stderr, "VMStack.getCallingClassLoader null\n");
    return 0;
}

int native_register_system(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Ljava/lang/System;", "currentTimeMillis", "()J", native_current_time_millis},
        {"Ljava/lang/System;", "nanoTime", "()J", native_nano_time},
        {"Ljava/lang/System;", "arraycopy", "(Ljava/lang/Object;ILjava/lang/Object;II)V",
         native_system_arraycopy},
        {"Ljava/lang/reflect/Array;", "newInstance", "(Ljava/lang/Class;I)Ljava/lang/Object;",
         native_array_new_instance},
        {"Ldalvik/system/VMStack;", "getCallingClassLoader", "()Ljava/lang/ClassLoader;",
         native_vmstack_get_calling_class_loader},
        {"Landroid/os/SystemClock;", "uptimeMillis", "()J", native_uptime_millis},
        {"Ljava/lang/ref/WeakReference;", "get", "()Ljava/lang/Object;", native_weak_reference_get},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
