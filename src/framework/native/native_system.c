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
    if (java_object_set_field(args[0].l, "referent", stored) != 0) {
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
    java_object_get_field(args[0].l, "referent", &stored);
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
    if (java_object_set_field(args[0].l, "value", stored) != 0) {
        return -1;
    }
    fprintf(stderr, "AtomicInteger.<init> %d\n", args[1].i);
    return 0;
}

struct HashEntry {
    JavaObject *map;
    void *key;
    void *value;
    struct HashEntry *next;
};

static struct HashEntry *hash_entries;

static struct HashEntry *hash_find(JavaObject *map, void *key)
{
    struct HashEntry *entry;

    for (entry = hash_entries; entry != NULL; entry = entry->next) {
        if (entry->map == map && entry->key == key) {
            return entry;
        }
    }
    return NULL;
}

static const char *ref_class(void *value)
{
    return java_object_check(value) ? java_object_class(value) : "null";
}

static int native_hash_map_get(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    struct HashEntry *entry;

    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    entry = hash_find(args[0].l, args[1].l);
    memset(result, 0, sizeof(*result));
    result->l = entry != NULL ? entry->value : NULL;
    fprintf(stderr, "HashMap.get %s -> %s\n", ref_class(args[1].l), ref_class(result->l));
    return 0;
}

static int native_hash_map_put(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    struct HashEntry *entry;
    void *previous = NULL;

    (void)rt;
    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    entry = hash_find(args[0].l, args[1].l);
    if (entry != NULL) {
        previous = entry->value;
        entry->value = args[2].l;
    } else {
        entry = calloc(1, sizeof(*entry));
        if (entry == NULL) {
            return -1;
        }
        entry->map = args[0].l;
        entry->key = args[1].l;
        entry->value = args[2].l;
        entry->next = hash_entries;
        hash_entries = entry;
    }
    memset(result, 0, sizeof(*result));
    result->l = previous;
    fprintf(stderr, "HashMap.put %s -> %s\n", ref_class(args[1].l), ref_class(args[2].l));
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
        {"Landroid/os/SystemClock;", "uptimeMillis", "()J", native_uptime_millis},
        {"Ljava/lang/ref/WeakReference;", "<init>", "(Ljava/lang/Object;)V",
         native_weak_reference_init},
        {"Ljava/lang/ref/WeakReference;", "get", "()Ljava/lang/Object;", native_weak_reference_get},
        {"Ljava/util/concurrent/atomic/AtomicInteger;", "<init>", "(I)V",
         native_atomic_integer_init},
        {"Ljava/util/HashMap;", "get", "(Ljava/lang/Object;)Ljava/lang/Object;", native_hash_map_get},
        {"Ljava/util/HashMap;", "put", "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;",
         native_hash_map_put},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
