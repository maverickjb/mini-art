#include "abi.h"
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

struct JniClass {
    char descriptor[256];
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
static struct JniClass jni_class;
static struct JniBinding jni_bindings[8];
static int jni_binding_count;

static void *jni_find_class(void *env, const char *name)
{
    size_t length;

    (void)env;
    if (name == NULL || name[0] == '\0') {
        return NULL;
    }
    length = strlen(name);
    if (length + 3 > sizeof(jni_class.descriptor)) {
        return NULL;
    }
    jni_class.descriptor[0] = 'L';
    memcpy(jni_class.descriptor + 1, name, length);
    jni_class.descriptor[length + 1] = ';';
    jni_class.descriptor[length + 2] = '\0';
    return &jni_class;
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
        fprintf(stderr, "jni native -> %s\n", java_object_text(value));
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
    struct JniClass *klass = clazz;
    int i;

    (void)env;
    if (methods == NULL || klass == NULL || klass->descriptor[0] != 'L' || jni_runtime == NULL) {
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
        if (runtime_register_native(jni_runtime, klass->descriptor, methods[i].name, methods[i].signature,
                                    slots[jni_binding_count]) != 0) {
            return -1;
        }
        fprintf(stderr, "RegisterNatives %s->%s%s\n", klass->descriptor, methods[i].name,
                methods[i].signature);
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

static int native_load_library(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *name;
    char entry[256];
    uint8_t *bytes = NULL;
    size_t size = 0;

    (void)result;
    if (argc < 1) {
        return -1;
    }
    name = native_arg_text(args, 0);
    if (name[0] == '\0') {
        return -1;
    }
    if (snprintf(entry, sizeof(entry), "lib/x86_64/lib%s.so", name) >= (int)sizeof(entry)) {
        return -1;
    }
    if (native_activity_apk() == NULL ||
        apk_read_entry(native_activity_apk(), entry, &bytes, &size) != 0) {
        fprintf(stderr, "System.loadLibrary %s missing %s\n", name, entry);
        return -1;
    }
    fprintf(stderr, "System.loadLibrary %s %s %zu\n", name, entry, size);
    {
        NativeLib *lib = native_loader_map(bytes, size);
        free(bytes);
        if (lib == NULL || jni_onload(lib, jni_vm(rt)) != 0) {
            native_loader_close(lib);
            return -1;
        }
    }
    return 0;
}

int native_register_system(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Ljava/lang/System;", "currentTimeMillis", "()J", native_current_time_millis},
        {"Ljava/lang/System;", "loadLibrary", "(Ljava/lang/String;)V", native_load_library},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
