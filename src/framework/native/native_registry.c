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
        {"Ljava/lang/Enum;", "compareTo", "(Ljava/lang/Enum;)I", native_enum_compare_to},
        {"Ljava/util/concurrent/TimeUnit;", "convert", "(JLjava/util/concurrent/TimeUnit;)J",
         native_time_unit_convert},
    };

    if (native_register_platform(rt) != 0 ||
        native_bind(rt, core, sizeof(core) / sizeof(core[0])) != 0 || define_time_units(rt) != 0 ||
        native_register_random(rt) != 0 || native_register_system(rt) != 0 ||
        native_register_thread(rt) != 0 || native_register_activity(rt) != 0 ||
        native_register_widget(rt) != 0 || native_register_media(rt) != 0 ||
        native_register_string(rt) != 0 || native_register_math(rt) != 0) {
        return -1;
    }
    return 0;
}
