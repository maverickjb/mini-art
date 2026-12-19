#include "abi.h"
#include "class_linker.h"
#include "native_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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

static int native_weak_reference_init(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = args[1].l;
    if (java_object_set_field(args[0].l, NULL, "referent", stored) != 0) {
        return -1;
    }
    fprintf(stderr, "WeakReference.<init> %s\n",
            java_object_check(args[1].l) ? java_object_class(args[1].l) : "null");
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

static int native_atomic_integer_init(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = args[1].i;
    if (java_object_set_field(args[0].l, NULL, "value", stored) != 0) {
        return -1;
    }
    fprintf(stderr, "AtomicInteger.<init> %d\n", args[1].i);
    return 0;
}

enum {
    JNI_OK = 0,
    JNI_VERSION_1_6 = 0x00010006,
    JNI_FIND_CLASS = 6,
    JNI_GET_ENV = 6,
    JNI_NEW_STRING_UTF = 167,
    JNI_REGISTER_NATIVES = 215,
    JNI_FN_COUNT = 220
};

struct JniNativeMethod {
    char *name;
    char *signature;
    void *fn;
};

typedef void (*JniSlot)(void);
typedef void *(*JniMethodFn)(void *env, void *receiver);

struct JniPtr {
    JniSlot *functions;
};

struct JniBinding {
    JniMethodFn fn;
    int returns_object;
};

static JniSlot env_slots[JNI_FN_COUNT];
static struct JniPtr env_object;
static JniSlot vm_slots[8];
static struct JniPtr vm_object;
static Runtime *jni_runtime;
static struct JniBinding jni_bindings[8];
static int jni_binding_count;

static int jni_descriptor(const char *name, char *out, size_t cap)
{
    size_t length;
    const char *body;

    if (name == NULL || name[0] == '\0') {
        return -1;
    }
    length = strlen(name);
    if (name[0] == '[') {
        body = name;
        while (*body == '[') {
            body++;
        }
        if (*body == '\0' || length + 1 > cap) {
            return -1;
        }
        if (strchr("BCDFIJSZV", *body) != NULL) {
            if (body[1] != '\0') {
                return -1;
            }
        } else if (*body != 'L' || body[1] == ';' || body[strlen(body) - 1] != ';') {
            return -1;
        }
        memcpy(out, name, length + 1);
        return 0;
    }
    if (strchr(name, '.') != NULL || strchr(name, ';') != NULL || length + 3 > cap) {
        return -1;
    }
    out[0] = 'L';
    memcpy(out + 1, name, length);
    out[length + 1] = ';';
    out[length + 2] = '\0';
    return 0;
}

static void *jni_find_class(void *env, const char *name)
{
    JavaObject *object;
    char descriptor[256];

    (void)env;
    if (jni_runtime == NULL || jni_descriptor(name, descriptor, sizeof(descriptor)) != 0) {
        return NULL;
    }
    object = runtime_class_object(jni_runtime, descriptor);
    if (object == NULL) {
        return NULL;
    }
    fprintf(stderr, "FindClass %s\n", descriptor);
    return object;
}

static void *jni_new_string_utf(void *env, const char *text)
{
    (void)env;
    return native_new_string(jni_runtime, text != NULL ? text : "");
}

static int invoke_binding(Runtime *rt, const JValue *args, uint32_t argc, JValue *result, int index)
{
    void *value;

    if (index < 0 || index >= jni_binding_count || jni_bindings[index].fn == NULL || result == NULL) {
        return -1;
    }
    jni_runtime = rt;
    value = jni_bindings[index].fn(&env_object, argc > 0 ? args[0].l : NULL);
    result->l = value;
    if (jni_bindings[index].returns_object && !java_object_check(value)) {
        return -1;
    }
    if (java_object_check(value)) {
        {
            char *shown = java_string_utf8(value);

            fprintf(stderr, "jni native -> %s\n", shown != NULL ? shown : "");
            free(shown);
        }
    }
    return 0;
}

static int invoke_binding_0(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    return invoke_binding(rt, args, argc, result, 0);
}

static int invoke_binding_1(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    return invoke_binding(rt, args, argc, result, 1);
}

static int invoke_binding_2(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    return invoke_binding(rt, args, argc, result, 2);
}

static int invoke_binding_3(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    return invoke_binding(rt, args, argc, result, 3);
}

static int jni_register_natives(void *env, void *clazz, const struct JniNativeMethod *methods, int count)
{
    static ArtNativeFn slots[] = {invoke_binding_0, invoke_binding_1, invoke_binding_2, invoke_binding_3};
    JavaObject *class_object = clazz;
    const char *descriptor;
    int i;

    (void)env;
    descriptor = class_linker_descriptor(java_object_represented_class(class_object));
    if (methods == NULL || descriptor == NULL ||
        (descriptor[0] != 'L' && descriptor[0] != '[') || jni_runtime == NULL) {
        return -1;
    }
    for (i = 0; i < count; i++) {
        const char *tail;
        if (jni_binding_count >= (int)(sizeof(slots) / sizeof(slots[0])) || methods[i].name == NULL ||
            methods[i].signature == NULL || methods[i].fn == NULL) {
            return -1;
        }
        tail = strrchr(methods[i].signature, ')');
        memcpy(&jni_bindings[jni_binding_count].fn, &methods[i].fn, sizeof(jni_bindings[0].fn));
        jni_bindings[jni_binding_count].returns_object = tail != NULL && (tail[1] == 'L' || tail[1] == '[');
        if (runtime_register_native(jni_runtime, descriptor, methods[i].name, methods[i].signature,
                                    slots[jni_binding_count]) != 0) {
            return -1;
        }
        fprintf(stderr, "RegisterNatives %s->%s%s\n", descriptor, methods[i].name, methods[i].signature);
        jni_binding_count++;
    }
    return JNI_OK;
}

static int jni_get_env(void *vm, void **out, int version)
{
    (void)vm;
    if (out == NULL || version != JNI_VERSION_1_6) {
        return -1;
    }
    *out = &env_object;
    return JNI_OK;
}

static void *jni_vm(Runtime *rt)
{
    jni_runtime = rt;
    memset(env_slots, 0, sizeof(env_slots));
    memset(vm_slots, 0, sizeof(vm_slots));
    env_object.functions = env_slots;
    vm_object.functions = vm_slots;
    env_slots[JNI_FIND_CLASS] = (JniSlot)jni_find_class;
    env_slots[JNI_NEW_STRING_UTF] = (JniSlot)jni_new_string_utf;
    env_slots[JNI_REGISTER_NATIVES] = (JniSlot)jni_register_natives;
    vm_slots[JNI_GET_ENV] = (JniSlot)jni_get_env;
    return &vm_object;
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

static int native_unsafe_object_field_offset(Runtime *rt, const JValue *args, uint32_t argc,
                                             JValue *result)
{
    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->j = 0;
    {
        JValue stored;
        char *name = NULL;

        memset(&stored, 0, sizeof(stored));
        if (java_object_check(args[1].l) &&
            java_object_get_field(args[1].l, "Ljava/lang/reflect/Field;", "name", &stored) == 0 &&
            java_object_check(stored.l)) {
            name = java_string_utf8(stored.l);
        }
        fprintf(stderr, "Unsafe.objectFieldOffset %s\n", name != NULL ? name : "");
        free(name);
    }
    return 0;
}

static int native_load_library(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *name;
    char entry[256];
    uint8_t *bytes = NULL;
    size_t size = 0;
    int rc = 0;

    (void)result;
    if (argc < 1) {
        return -1;
    }
    if (java_object_check(args[0].l)) {
        encoded = java_string_utf8(args[0].l);
    }
    name = encoded != NULL ? encoded : "";
    if (name[0] == '\0' ||
        snprintf(entry, sizeof(entry), "lib/x86_64/lib%s.so", name) >= (int)sizeof(entry)) {
        free(encoded);
        return -1;
    }
    if (native_activity_apk() == NULL ||
        apk_read_entry(native_activity_apk(), entry, &bytes, &size) != 0) {
        fprintf(stderr, "System.loadLibrary %s missing %s\n", name, entry);
        free(encoded);
        return -1;
    }
    fprintf(stderr, "System.loadLibrary %s %s %zu\n", name, entry, size);
    {
        NativeLib *lib = native_loader_map(bytes, size);
        free(bytes);
        if (lib == NULL || jni_onload(lib, jni_vm(rt)) != 0) {
            native_loader_close(lib);
            rc = -1;
        }
    }
    free(encoded);
    return rc;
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
        {"Ljava/lang/System;", "loadLibrary", "(Ljava/lang/String;)V", native_load_library},
        {"Ldalvik/system/VMStack;", "getCallingClassLoader", "()Ljava/lang/ClassLoader;",
         native_vmstack_get_calling_class_loader},
        {"Lsun/misc/Unsafe;", "objectFieldOffset", "(Ljava/lang/reflect/Field;)J",
         native_unsafe_object_field_offset},
        {"Landroid/os/SystemClock;", "uptimeMillis", "()J", native_uptime_millis},
        {"Ljava/lang/ref/WeakReference;", "<init>", "(Ljava/lang/Object;)V",
         native_weak_reference_init},
        {"Ljava/lang/ref/WeakReference;", "get", "()Ljava/lang/Object;", native_weak_reference_get},
        {"Ljava/util/concurrent/atomic/AtomicInteger;", "<init>", "(I)V",
         native_atomic_integer_init},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
