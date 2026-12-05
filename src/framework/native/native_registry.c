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

static int enum_ordinal_value(JavaObject *object, int32_t *ordinal)
{
    JValue stored;

    if (ordinal == NULL || !java_object_check(object)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(object, "ordinal", &stored) != 0) {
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
    fprintf(stderr, "TimeUnit.convert %lld %s -> %s = %lld\n", (long long)args[1].j,
            java_object_text(source), java_object_text(args[0].l), (long long)converted);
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

static int native_class_get_declared_field(Runtime *rt, const JValue *args, uint32_t argc,
                                           JValue *result)
{
    JavaObject *field;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    field = java_object_new(rt, "Ljava/lang/reflect/Field;");
    if (field == NULL) {
        return -1;
    }
    java_object_set_text(field, native_arg_text(args, 1));
    memset(result, 0, sizeof(*result));
    result->l = field;
    fprintf(stderr, "Class.getDeclaredField %s\n", java_object_text(field));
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
    fprintf(stderr, "Class.getName %s\n", name);
    value = native_new_string(rt, name);
    free(name);
    if (value == NULL) {
        return -1;
    }
    result->l = value;
    return 0;
}

static int32_t java_string_hash(const char *text)
{
    const unsigned char *cursor = (const unsigned char *)(text != NULL ? text : "");
    uint32_t hash = 0;

    while (*cursor != '\0') {
        uint32_t unit;

        if (*cursor < 0x80) {
            unit = *cursor++;
        } else if ((*cursor & 0xe0) == 0xc0 && cursor[1] != '\0') {
            unit = ((uint32_t)(cursor[0] & 0x1f) << 6) | (cursor[1] & 0x3f);
            cursor += 2;
        } else if ((*cursor & 0xf0) == 0xe0 && cursor[1] != '\0' && cursor[2] != '\0') {
            unit = ((uint32_t)(cursor[0] & 0x0f) << 12) | ((uint32_t)(cursor[1] & 0x3f) << 6) |
                   (cursor[2] & 0x3f);
            cursor += 3;
        } else if ((*cursor & 0xf8) == 0xf0 && cursor[1] != '\0' && cursor[2] != '\0' &&
                   cursor[3] != '\0') {
            uint32_t point = ((uint32_t)(cursor[0] & 0x07) << 18) |
                             ((uint32_t)(cursor[1] & 0x3f) << 12) |
                             ((uint32_t)(cursor[2] & 0x3f) << 6) | (cursor[3] & 0x3f);

            cursor += 4;
            hash = hash * 31u + (0xD800u + ((point - 0x10000u) >> 10));
            unit = 0xDC00u + ((point - 0x10000u) & 0x3ffu);
        } else {
            unit = *cursor++;
        }
        hash = hash * 31u + unit;
    }
    return (int32_t)hash;
}

static int native_object_hash_code(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *desc;
    int32_t hash;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    desc = java_object_class(args[0].l);
    if (desc != NULL && strcmp(desc, "Ljava/lang/String;") == 0) {
        hash = java_string_hash(java_object_text(args[0].l));
    } else {
        hash = (int32_t)(uintptr_t)args[0].l;
    }
    memset(result, 0, sizeof(*result));
    result->i = hash;
    fprintf(stderr, "hashCode %s %#x\n", desc != NULL ? desc : "?", (unsigned)hash);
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
    java_object_set_text(unit, name);
    memset(&stored, 0, sizeof(stored));
    stored.l = label;
    if (java_object_set_field(unit, "name", stored) != 0) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = ordinal;
    if (java_object_set_field(unit, "ordinal", stored) != 0 ||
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
        {"Ljava/lang/Object;", "<init>", "()V", native_return_void},
        {"Ljava/lang/Object;", "getClass", "()Ljava/lang/Class;", native_object_get_class},
        {"Ljava/lang/Object;", "hashCode", "()I", native_object_hash_code},
        {"Ljava/lang/String;", "hashCode", "()I", native_object_hash_code},
        {"Ljava/lang/Class;", "getDeclaredField", "(Ljava/lang/String;)Ljava/lang/reflect/Field;",
         native_class_get_declared_field},
        {"Ljava/lang/Class;", "getEnumConstants", "()[Ljava/lang/Object;",
         native_class_get_enum_constants},
        {"Ljava/lang/Class;", "getName", "()Ljava/lang/String;", native_class_get_name},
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
