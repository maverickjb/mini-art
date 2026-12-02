#include "class_linker.h"
#include "native_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int native_bind(Runtime *rt, const struct NativeBinding *rows, size_t count)
{
    size_t i;

    for (i = 0; i < count; i++) {
        if (runtime_register_native(rt, rows[i].class_desc, rows[i].name, rows[i].proto, rows[i].fn) !=
            0) {
            return -1;
        }
    }
    return 0;
}

static int native_enum_init(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue name;
    JValue ordinal;

    (void)rt;
    (void)result;
    if (argc < 3 || !java_object_check(args[0].l) || !java_object_check(args[1].l)) {
        return -1;
    }
    memset(&name, 0, sizeof(name));
    name.l = args[1].l;
    memset(&ordinal, 0, sizeof(ordinal));
    ordinal.i = args[2].i;
    if (java_object_set_field(args[0].l, "name", name) != 0 ||
        java_object_set_field(args[0].l, "ordinal", ordinal) != 0) {
        return -1;
    }
    fprintf(stderr, "Enum.<init> %s %d\n", java_object_text(args[1].l), args[2].i);
    return 0;
}

static int native_enum_ordinal(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, "ordinal", &stored) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = stored.i;
    fprintf(stderr, "Enum.ordinal %d\n", stored.i);
    return 0;
}

static int native_exception_init(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    java_object_set_text(args[0].l, native_arg_text(args, 1));
    return 0;
}

static int extends_enum(Runtime *rt, const char *desc)
{
    const char *cursor;
    int depth;

    if (desc == NULL || strcmp(desc, "Ljava/lang/Enum;") == 0) {
        return 0;
    }
    cursor = runtime_super_descriptor(rt, desc);
    for (depth = 0; cursor != NULL && depth < 32; depth++) {
        if (strcmp(cursor, "Ljava/lang/Enum;") == 0) {
            return 1;
        }
        cursor = runtime_super_descriptor(rt, cursor);
    }
    return 0;
}

static int native_class_get_enum_constants(Runtime *rt, const JValue *args, uint32_t argc,
                                           JValue *result)
{
    ArtClass *klass;
    const char *desc;
    char *array_desc;
    ArtField *field;
    JValue *slot;
    JavaObject *values;
    JavaObject *copy;
    JavaObject **src = NULL;
    JavaObject **dst = NULL;
    int32_t length;
    size_t desc_len;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    klass = java_object_represented_class(args[0].l);
    desc = class_linker_descriptor(klass);
    if (!extends_enum(rt, desc)) {
        fprintf(stderr, "getEnumConstants %s null\n", desc != NULL ? desc : "?");
        result->l = NULL;
        return 0;
    }
    if (runtime_initialize_class(rt, desc) != 0) {
        return -1;
    }
    desc_len = strlen(desc);
    array_desc = malloc(desc_len + 2);
    if (array_desc == NULL) {
        return -1;
    }
    array_desc[0] = '[';
    memcpy(array_desc + 1, desc, desc_len + 1);
    field = class_linker_find_static_type(klass, array_desc);
    free(array_desc);
    slot = class_linker_static_value(field);
    values = slot != NULL ? slot->l : NULL;
    if (java_object_array_data(values, &length, NULL, (void **)&src) != 0 || length < 0) {
        return -1;
    }
    copy = java_object_new_array(rt, java_object_class(values), length);
    if (copy == NULL ||
        (length > 0 && java_object_array_data(copy, NULL, NULL, (void **)&dst) != 0)) {
        return -1;
    }
    if (length > 0) {
        memcpy(dst, src, (size_t)length * sizeof(*dst));
    }
    fprintf(stderr, "getEnumConstants %s %d\n", desc, length);
    result->l = copy;
    return 0;
}

static int native_object_get_class(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *desc;
    JavaObject *class_object;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    desc = java_object_class(args[0].l);
    class_object = runtime_class_object(rt, desc);
    if (class_object == NULL) {
        return -1;
    }
    fprintf(stderr, "getClass %s\n", desc != NULL ? desc : "?");
    result->l = class_object;
    return 0;
}

int native_register_framework(Runtime *rt)
{
    static const struct NativeBinding core[] = {
        {"Ljava/lang/Object;", "<init>", "()V", native_return_void},
        {"Ljava/lang/Object;", "getClass", "()Ljava/lang/Class;", native_object_get_class},
        {"Ljava/lang/Class;", "getEnumConstants", "()[Ljava/lang/Object;",
         native_class_get_enum_constants},
        {"Ljava/lang/Enum;", "<init>", "(Ljava/lang/String;I)V", native_enum_init},
        {"Ljava/lang/Enum;", "ordinal", "()I", native_enum_ordinal},
        {"Ljava/lang/RuntimeException;", "<init>", "(Ljava/lang/String;)V", native_exception_init},
    };

    if (native_bind(rt, core, sizeof(core) / sizeof(core[0])) != 0 ||
        native_register_random(rt) != 0 || native_register_system(rt) != 0 ||
        native_register_thread(rt) != 0 || native_register_activity(rt) != 0 ||
        native_register_widget(rt) != 0 || native_register_media(rt) != 0 ||
        native_register_string(rt) != 0 || native_register_math(rt) != 0) {
        return -1;
    }
    return 0;
}
