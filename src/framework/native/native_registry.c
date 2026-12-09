#include "class_linker.h"
#include "native_internal.h"

#include <stdint.h>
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
    char *encoded = NULL;
    const char *text;

    (void)rt;
    (void)result;
    if (argc < 3 || !java_object_check(args[0].l) || !java_object_check(args[1].l)) {
        return -1;
    }
    memset(&name, 0, sizeof(name));
    name.l = args[1].l;
    memset(&ordinal, 0, sizeof(ordinal));
    ordinal.i = args[2].i;
    if (java_object_set_field(args[0].l, NULL, "name", name) != 0 ||
        java_object_set_field(args[0].l, NULL, "ordinal", ordinal) != 0) {
        return -1;
    }
    encoded = java_string_utf8(args[1].l);
    text = encoded != NULL ? encoded : "";
    fprintf(stderr, "Enum.<init> %s %d\n", text, args[2].i);
    free(encoded);
    return 0;
}

static int enum_ordinal_value(JavaObject *object, int32_t *ordinal)
{
    JValue stored;

    if (ordinal == NULL || !java_object_check(object)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(object, NULL, "ordinal", &stored) != 0) {
        return -1;
    }
    *ordinal = stored.i;
    return 0;
}

static int native_enum_ordinal(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    int32_t ordinal;

    (void)rt;
    if (argc < 1 || result == NULL || enum_ordinal_value(args[0].l, &ordinal) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = ordinal;
    fprintf(stderr, "Enum.ordinal %d\n", ordinal);
    return 0;
}

static int native_enum_compare_to(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    int32_t left;
    int32_t right;
    const char *left_class;
    const char *right_class;

    (void)rt;
    if (argc < 2 || result == NULL || enum_ordinal_value(args[0].l, &left) != 0 ||
        enum_ordinal_value(args[1].l, &right) != 0) {
        return -1;
    }
    left_class = java_object_class(args[0].l);
    right_class = java_object_class(args[1].l);
    if (left_class == NULL || right_class == NULL || strcmp(left_class, right_class) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = left - right;
    fprintf(stderr, "Enum.compareTo %d %d -> %d\n", left, right, result->i);
    return 0;
}

static int64_t time_unit_scale(int32_t ordinal)
{
    static const int64_t scale[] = {1LL,
                                    1000LL,
                                    1000000LL,
                                    1000000000LL,
                                    60000000000LL,
                                    3600000000000LL,
                                    86400000000000LL};

    if (ordinal < 0 || (size_t)ordinal >= sizeof(scale) / sizeof(scale[0])) {
        return 0;
    }
    return scale[ordinal];
}

/* OpenJDK TimeUnit.cvt: multiply when the source is finer, divide when it is coarser,
 * and saturate at the long limits. */
static int64_t time_unit_cvt(int64_t duration, int64_t destination, int64_t source)
{
    int64_t factor;
    int64_t limit;

    if (source == destination) {
        return duration;
    }
    if (source < destination) {
        return duration / (destination / source);
    }
    factor = source / destination;
    limit = INT64_MAX / factor;
    if (duration > limit) {
        return INT64_MAX;
    }
    if (duration < -limit) {
        return INT64_MIN;
    }
    return duration * factor;
}

static int native_time_unit_convert(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    int32_t destination_ordinal;
    int32_t source_ordinal;
    int64_t destination_scale;
    int64_t source_scale;
    int64_t converted;
    JavaObject *source = NULL;
    uint32_t i;

    (void)rt;
    if (argc < 3 || result == NULL || enum_ordinal_value(args[0].l, &destination_ordinal) != 0) {
        return -1;
    }
    for (i = argc; i > 1; i--) {
        if (java_object_check(args[i - 1].l)) {
            source = args[i - 1].l;
            break;
        }
    }
    if (enum_ordinal_value(source, &source_ordinal) != 0) {
        return -1;
    }
    destination_scale = time_unit_scale(destination_ordinal);
    source_scale = time_unit_scale(source_ordinal);
    if (destination_scale == 0 || source_scale == 0) {
        return -1;
    }
    converted = time_unit_cvt(args[1].j, destination_scale, source_scale);
    memset(result, 0, sizeof(*result));
    result->j = converted;
    {
        char *from = java_string_utf8(source);
        char *to = java_string_utf8(args[0].l);

        fprintf(stderr, "TimeUnit.convert %lld %s -> %s = %lld\n", (long long)args[1].j,
                from != NULL ? from : "", to != NULL ? to : "", (long long)converted);
        free(from);
        free(to);
    }
    return 0;
}

static int native_exception_init(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *message;

    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    if (java_object_check(args[1].l)) {
        encoded = java_string_utf8(args[1].l);
    }
    message = encoded != NULL ? encoded : "";
    java_string_set_value(rt, args[0].l, message);
    free(encoded);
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
    ArtClass *klass;
    JavaObject *class_object;
    const char *desc;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    klass = java_object_klass(args[0].l);
    class_object = runtime_class_object_for(rt, klass);
    if (class_object == NULL) {
        return -1;
    }
    desc = class_linker_descriptor(klass);
    fprintf(stderr, "getClass %s\n", desc != NULL ? desc : "?");
    result->l = class_object;
    return 0;
}

static int native_class_get_declared_field(Runtime *rt, const JValue *args, uint32_t argc,
                                           JValue *result)
{
    JavaObject *field;
    char *encoded = NULL;
    const char *name;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (java_object_check(args[1].l)) {
        encoded = java_string_utf8(args[1].l);
    }
    name = encoded != NULL ? encoded : "";
    field = java_object_new(rt, "Ljava/lang/reflect/Field;");
    if (field == NULL) {
        free(encoded);
        return -1;
    }
    java_string_set_value(rt, field, name);
    memset(result, 0, sizeof(*result));
    result->l = field;
    fprintf(stderr, "Class.getDeclaredField %s\n", name);
    free(encoded);
    return 0;
}

static int native_class_get_name(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *desc;
    char *name;
    size_t length;
    size_t i;
    JavaObject *value;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    desc = class_linker_descriptor(java_object_represented_class(args[0].l));
    if (desc == NULL) {
        return -1;
    }
    length = strlen(desc);
    name = malloc(length + 1);
    if (name == NULL) {
        return -1;
    }
    if (length >= 2 && desc[0] == 'L' && desc[length - 1] == ';') {
        memcpy(name, desc + 1, length - 2);
        name[length - 2] = '\0';
        for (i = 0; name[i] != '\0'; i++) {
            if (name[i] == '/') {
                name[i] = '.';
            }
        }
    } else {
        memcpy(name, desc, length + 1);
    }
    fprintf(stderr, "Class.getNameNative %s\n", name);
    value = native_new_string(rt, name);
    free(name);
    if (value == NULL) {
        return -1;
    }
    result->l = value;
    return 0;
}

static const char *represented_descriptor(const JValue *args)
{
    if (args == NULL || !java_object_check(args[0].l)) {
        return NULL;
    }
    return class_linker_descriptor(java_object_represented_class(args[0].l));
}

static const ArtClass *represented_class(const JValue *args)
{
    if (args == NULL || !java_object_check(args[0].l)) {
        return NULL;
    }
    return java_object_represented_class(args[0].l);
}

/* Android 9 declares this native. The answer is the InnerClass annotation, not the descriptor. */
static int native_class_is_anonymous(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const ArtClass *klass;
    const char *desc;

    (void)rt;
    if (argc < 1 || result == NULL || (klass = represented_class(args)) == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = class_linker_is_anonymous(klass);
    desc = class_linker_descriptor(klass);
    fprintf(stderr, "Class.isAnonymousClass %s %s\n", desc != NULL ? desc : "?",
            result->i ? "true" : "false");
    return 0;
}

static int native_class_get_enclosing(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const ArtClass *klass;
    const char *desc;
    const char *enclosing;

    if (argc < 1 || result == NULL || (klass = represented_class(args)) == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    desc = class_linker_descriptor(klass);
    enclosing = class_linker_enclosing_class(klass);
    if (enclosing == NULL) {
        fprintf(stderr, "Class.getEnclosingClass %s null\n", desc != NULL ? desc : "?");
        return 0;
    }
    result->l = runtime_class_object(rt, enclosing);
    fprintf(stderr, "Class.getEnclosingClass %s %s\n", desc != NULL ? desc : "?", enclosing);
    return result->l != NULL ? 0 : -1;
}

static int native_class_get_declaring(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const ArtClass *klass;
    const char *desc;
    const char *declaring;

    if (argc < 1 || result == NULL || (klass = represented_class(args)) == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    desc = class_linker_descriptor(klass);
    declaring = class_linker_declaring_class(klass);
    if (declaring == NULL) {
        fprintf(stderr, "Class.getDeclaringClass %s null\n", desc != NULL ? desc : "?");
        return 0;
    }
    result->l = runtime_class_object(rt, declaring);
    fprintf(stderr, "Class.getDeclaringClass %s %s\n", desc != NULL ? desc : "?", declaring);
    return result->l != NULL ? 0 : -1;
}

static int native_class_inner_name(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const ArtClass *klass;
    const char *inner;

    if (argc < 1 || result == NULL || (klass = represented_class(args)) == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    inner = class_linker_inner_name(klass);
    if (inner == NULL) {
        return 0;
    }
    result->l = native_new_string(rt, inner);
    return result->l != NULL ? 0 : -1;
}

/* EnclosingMethod is stored on the class. A java.lang.reflect.Method or Constructor
 * is not built from it yet, so this stays null. */
static int native_class_enclosing_member(Runtime *rt, const JValue *args, uint32_t argc,
                                         JValue *result)
{
    const char *desc;

    (void)rt;
    if (argc < 1 || result == NULL || (desc = represented_descriptor(args)) == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    fprintf(stderr, "Class.getEnclosingMethod/Constructor %s unimplemented\n", desc);
    return 0;
}

/*
 * Object.identityHashCode reads shadow$_monitor_ and, when the top two bits are
 * kStateHash (0x80000000), returns the low 28 bits. This runtime keeps monitors
 * on ObjectMonitor and leaves that field at 0, so the Java method always reaches
 * this native. The value stored on the object stays put if the object moves.
 */
static int native_identity_hash_code(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    uint32_t hash;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    hash = java_object_identity_hash_code(args[0].l);
    if (hash == 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = (int32_t)hash;
    fprintf(stderr, "identityHashCode %s %#x\n", java_object_class(args[0].l), (unsigned)hash);
    return 0;
}

static int define_time_unit(Runtime *rt, const char *name, int32_t ordinal)
{
    JavaObject *unit;
    JavaObject *label;
    JValue stored;

    unit = java_object_new(rt, "Ljava/util/concurrent/TimeUnit;");
    label = native_new_string(rt, name);
    if (unit == NULL || label == NULL) {
        return -1;
    }
    java_string_set_value(rt, unit, name);
    memset(&stored, 0, sizeof(stored));
    stored.l = label;
    if (java_object_set_field(unit, NULL, "name", stored) != 0) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = ordinal;
    if (java_object_set_field(unit, NULL, "ordinal", stored) != 0 ||
        runtime_define_static_object(rt, "Ljava/util/concurrent/TimeUnit;", name,
                                     "Ljava/util/concurrent/TimeUnit;", unit) != 0) {
        return -1;
    }
    return 0;
}

static int define_time_units(Runtime *rt)
{
    static const char *names[] = {"NANOSECONDS", "MICROSECONDS", "MILLISECONDS", "SECONDS",
                                  "MINUTES",    "HOURS",        "DAYS"};
    size_t i;

    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (define_time_unit(rt, names[i], (int32_t)i) != 0) {
            return -1;
        }
    }
    return 0;
}

int native_register_framework(Runtime *rt)
{
    static const struct NativeBinding core[] = {
        {"Ljava/lang/Object;", "getClass", "()Ljava/lang/Class;", native_object_get_class},
        {"Ljava/lang/Object;", "identityHashCodeNative", "(Ljava/lang/Object;)I",
         native_identity_hash_code},
        {"Ljava/lang/Class;", "getDeclaredField", "(Ljava/lang/String;)Ljava/lang/reflect/Field;",
         native_class_get_declared_field},
        {"Ljava/lang/Class;", "getEnumConstants", "()[Ljava/lang/Object;",
         native_class_get_enum_constants},
        {"Ljava/lang/Class;", "getNameNative", "()Ljava/lang/String;", native_class_get_name},
    {"Ljava/lang/Class;", "isAnonymousClass", "()Z", native_class_is_anonymous},
    {"Ljava/lang/Class;", "getEnclosingClass", "()Ljava/lang/Class;", native_class_get_enclosing},
    {"Ljava/lang/Class;", "getDeclaringClass", "()Ljava/lang/Class;", native_class_get_declaring},
    {"Ljava/lang/Class;", "getInnerClassName", "()Ljava/lang/String;", native_class_inner_name},
        {"Ljava/lang/Class;", "getEnclosingMethodNative", "()Ljava/lang/reflect/Method;",
         native_class_enclosing_member},
        {"Ljava/lang/Class;", "getEnclosingConstructorNative", "()Ljava/lang/reflect/Constructor;",
         native_class_enclosing_member},
        {"Ljava/lang/Enum;", "<init>", "(Ljava/lang/String;I)V", native_enum_init},
        {"Ljava/lang/Enum;", "ordinal", "()I", native_enum_ordinal},
        {"Ljava/lang/Enum;", "compareTo", "(Ljava/lang/Enum;)I", native_enum_compare_to},
        {"Ljava/util/concurrent/TimeUnit;", "convert", "(JLjava/util/concurrent/TimeUnit;)J",
         native_time_unit_convert},
        {"Ljava/lang/RuntimeException;", "<init>", "(Ljava/lang/String;)V", native_exception_init},
    };

    if (native_bind(rt, core, sizeof(core) / sizeof(core[0])) != 0 || define_time_units(rt) != 0 ||
        native_register_random(rt) != 0 || native_register_system(rt) != 0 ||
        native_register_thread(rt) != 0 || native_register_activity(rt) != 0 ||
        native_register_widget(rt) != 0 || native_register_media(rt) != 0 ||
        native_register_string(rt) != 0 || native_register_math(rt) != 0) {
        return -1;
    }
    return 0;
}
