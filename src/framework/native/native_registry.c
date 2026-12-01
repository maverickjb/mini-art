#include "native_internal.h"

#include <stdio.h>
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
        {"Ljava/lang/Enum;", "<init>", "(Ljava/lang/String;I)V", native_enum_init},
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
