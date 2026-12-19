#include "native_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

JavaObject *native_new_string(Runtime *rt, const char *text)
{
    JavaObject *object = java_object_new(rt, "Ljava/lang/String;");

    if (text == NULL) {
        text = "";
    }
    if (object != NULL) {
        java_string_set_value(rt, object, text);
    }
    return object;
}

static int utf8_encode(uint32_t code, char *out)
{
    if (code < 0x80) {
        out[0] = (char)code;
        return 1;
    }
    if (code < 0x800) {
        out[0] = (char)(0xc0 | (code >> 6));
        out[1] = (char)(0x80 | (code & 0x3f));
        return 2;
    }
    if (code < 0x10000) {
        out[0] = (char)(0xe0 | (code >> 12));
        out[1] = (char)(0x80 | ((code >> 6) & 0x3f));
        out[2] = (char)(0x80 | (code & 0x3f));
        return 3;
    }
    out[0] = (char)(0xf0 | (code >> 18));
    out[1] = (char)(0x80 | ((code >> 12) & 0x3f));
    out[2] = (char)(0x80 | ((code >> 6) & 0x3f));
    out[3] = (char)(0x80 | (code & 0x3f));
    return 4;
}

static int native_string_fast_substring(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    int32_t start;
    int32_t count;
    int32_t array_length;
    int width;
    void *data;
    const uint16_t *units;
    char *utf8;
    size_t used;
    int32_t i;
    JavaObject *object;

    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    start = args[1].i;
    count = args[2].i;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, "Ljava/lang/String;", "value", &stored) != 0 ||
        !java_object_check(stored.l) || strcmp(java_object_class(stored.l), "[C") != 0 ||
        java_object_array_data(stored.l, &array_length, &width, &data) != 0 || width != 2 ||
        start < 0 || count < 0 || start > array_length - count) {
        return -1;
    }
    units = data;
    utf8 = malloc((size_t)count * 3 + 1);
    if (utf8 == NULL) {
        return -1;
    }
    used = 0;
    for (i = start; i < start + count;) {
        uint32_t code = units[i++];

        if (code >= 0xd800u && code <= 0xdbffu && i < start + count) {
            uint32_t low = units[i];

            if (low >= 0xdc00u && low <= 0xdfffu) {
                i++;
                code = 0x10000u + ((code - 0xd800u) << 10) + (low - 0xdc00u);
            }
        }
        used += (size_t)utf8_encode(code, utf8 + used);
    }
    utf8[used] = '\0';
    object = native_new_string(rt, utf8);
    free(utf8);
    if (object == NULL) {
        return -1;
    }
    result->l = object;
    return 0;
}

static int append_text(Runtime *rt, JavaObject *builder, const char *extra)
{
    char *current_buf = NULL;
    const char *current;
    size_t current_len;
    size_t extra_len;
    char *combined;

    if (!java_object_check(builder)) {
        return -1;
    }
    current_buf = java_string_utf8(builder);
    current = current_buf != NULL ? current_buf : "";
    current_len = strlen(current);
    extra_len = extra != NULL ? strlen(extra) : 0;
    combined = malloc(current_len + extra_len + 1);
    if (combined == NULL) {
        free(current_buf);
        return -1;
    }
    memcpy(combined, current, current_len);
    if (extra_len > 0) {
        memcpy(combined + current_len, extra, extra_len);
    }
    combined[current_len + extra_len] = '\0';
    java_string_set_value(rt, builder, combined);
    free(combined);
    free(current_buf);
    return 0;
}

static int native_string_char_at(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    int32_t index;
    int32_t length;
    int width;
    void *data;

    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    index = args[1].i;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, "Ljava/lang/String;", "value", &stored) != 0 ||
        !java_object_check(stored.l) || strcmp(java_object_class(stored.l), "[C") != 0 ||
        java_object_array_data(stored.l, &length, &width, &data) != 0 || width != 2 ||
        index < 0 || index >= length) {
        return -1;
    }
    result->i = ((const uint16_t *)data)[index];
    return 0;
}

static int native_string_get_chars_no_check(Runtime *rt, const JValue *args, uint32_t argc,
                                            JValue *result)
{
    JValue stored;
    int32_t start;
    int32_t end;
    int32_t index;
    int32_t count;
    int32_t src_length;
    int32_t dst_length;
    int width;
    void *src_data;
    void *dst_data;

    (void)rt;
    (void)result;
    if (argc < 5 || !java_object_check(args[0].l) || !java_object_check(args[3].l)) {
        return -1;
    }
    start = args[1].i;
    end = args[2].i;
    index = args[4].i;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, "Ljava/lang/String;", "value", &stored) != 0 ||
        !java_object_check(stored.l) || strcmp(java_object_class(stored.l), "[C") != 0 ||
        java_object_array_data(stored.l, &src_length, &width, &src_data) != 0 || width != 2 ||
        strcmp(java_object_class(args[3].l), "[C") != 0 ||
        java_object_array_data(args[3].l, &dst_length, &width, &dst_data) != 0 || width != 2 ||
        start < 0 || end < start || index < 0 || start > src_length || index > dst_length) {
        return -1;
    }
    count = end - start;
    if (count > src_length - start || count > dst_length - index) {
        return -1;
    }
    if (count > 0) {
        memcpy((uint16_t *)dst_data + index, (const uint16_t *)src_data + start,
               (size_t)count * sizeof(uint16_t));
    }
    return 0;
}

static int native_string_do_replace(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    uint16_t old_char;
    uint16_t new_char;
    int32_t count;
    int width;
    void *data;
    uint16_t *units;
    char *utf8;
    size_t used;
    int32_t i;
    JavaObject *object;

    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    old_char = (uint16_t)args[1].i;
    new_char = (uint16_t)args[2].i;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, "Ljava/lang/String;", "value", &stored) != 0 ||
        !java_object_check(stored.l) || strcmp(java_object_class(stored.l), "[C") != 0 ||
        java_object_array_data(stored.l, &count, &width, &data) != 0 || width != 2 || count < 0) {
        return -1;
    }
    units = malloc((size_t)count * sizeof(*units));
    utf8 = malloc((size_t)count * 3 + 1);
    if ((count > 0 && units == NULL) || utf8 == NULL) {
        free(units);
        free(utf8);
        return -1;
    }
    if (count > 0) {
        memcpy(units, data, (size_t)count * sizeof(*units));
    }
    for (i = 0; i < count; i++) {
        if (units[i] == old_char) {
            units[i] = new_char;
        }
    }
    used = 0;
    for (i = 0; i < count;) {
        uint32_t code = units[i++];

        if (code >= 0xd800u && code <= 0xdbffu && i < count) {
            uint32_t low = units[i];

            if (low >= 0xdc00u && low <= 0xdfffu) {
                i++;
                code = 0x10000u + ((code - 0xd800u) << 10) + (low - 0xdc00u);
            }
        }
        used += (size_t)utf8_encode(code, utf8 + used);
    }
    utf8[used] = '\0';
    object = native_new_string(rt, utf8);
    free(units);
    free(utf8);
    if (object == NULL) {
        return -1;
    }
    result->l = object;
    return 0;
}

static int native_integer_to_string(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char buf[32];
    JavaObject *object;

    if (argc < 1 || result == NULL) {
        return -1;
    }
    snprintf(buf, sizeof(buf), "%d", args[0].i);
    object = native_new_string(rt, buf);
    if (object == NULL) {
        return -1;
    }
    result->l = object;
    return 0;
}

static int native_double_to_string(Runtime *rt, const JValue *args, uint32_t argc,
                                   JValue *result)
{
    char buf[64];
    JavaObject *object;

    if (argc < 1 || result == NULL) {
        return -1;
    }
    snprintf(buf, sizeof(buf), "%.12g", args[0].d);
    object = native_new_string(rt, buf);
    if (object == NULL) {
        return -1;
    }
    result->l = object;
    return 0;
}

static int native_string_to_string(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *object;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (strcmp(java_object_class(args[0].l), "Ljava/lang/String;") == 0) {
        result->l = (void *)args[0].l;
        return 0;
    }
    {
        char *encoded = java_string_utf8(args[0].l);
        const char *text = encoded != NULL ? encoded : "";

        object = native_new_string(rt, text);
        free(encoded);
    }
    if (object == NULL) {
        return -1;
    }
    result->l = object;
    return 0;
}

static int native_builder_init(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)result;
    if (argc < 1 || !java_object_check(args[0].l)) {
        return -1;
    }
    java_string_set_value(rt, args[0].l, "");
    return 0;
}

static int native_builder_init_capacity(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l) || args[1].i < 0) {
        return -1;
    }
    java_string_set_value(rt, args[0].l, "");
    fprintf(stderr, "StringBuilder.<init> capacity %d\n", args[1].i);
    return 0;
}

static int native_builder_init_string(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *text;

    (void)result;
    if (argc < 2 || !java_object_check(args[0].l) || !java_object_check(args[1].l)) {
        return -1;
    }
    encoded = java_string_utf8(args[1].l);
    text = encoded != NULL ? encoded : "";
    java_string_set_value(rt, args[0].l, text);
    fprintf(stderr, "StringBuilder.<init> %s\n", text);
    free(encoded);
    return 0;
}

static int native_builder_append_text(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *extra;

    if (argc < 2 || result == NULL) {
        return -1;
    }
    if (java_object_check(args[1].l)) {
        encoded = java_string_utf8(args[1].l);
        extra = encoded != NULL ? encoded : "";
    } else {
        extra = "null";
    }
    if (append_text(rt, args[0].l, extra) != 0) {
        free(encoded);
        return -1;
    }
    free(encoded);
    result->l = (void *)args[0].l;
    return 0;
}

static int native_builder_append_char(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char extra[4];
    int size;

    if (argc < 2 || result == NULL) {
        return -1;
    }
    size = utf8_encode((uint32_t)args[1].i & 0xffffu, extra);
    extra[size] = '\0';
    if (append_text(rt, args[0].l, extra) != 0) {
        return -1;
    }
    result->l = (void *)args[0].l;
    return 0;
}

static int native_builder_append_int(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char buf[32];

    if (argc < 2 || result == NULL) {
        return -1;
    }
    snprintf(buf, sizeof(buf), "%d", args[1].i);
    if (append_text(rt, args[0].l, buf) != 0) {
        return -1;
    }
    result->l = (void *)args[0].l;
    return 0;
}

static int native_builder_append_double(Runtime *rt, const JValue *args, uint32_t argc,
                                        JValue *result)
{
    char buf[64];

    if (argc < 2 || result == NULL) {
        return -1;
    }
    snprintf(buf, sizeof(buf), "%.12g", args[1].d);
    if (append_text(rt, args[0].l, buf) != 0) {
        return -1;
    }
    result->l = (void *)args[0].l;
    return 0;
}

static int native_parse_int(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *text;
    char *end = NULL;
    long value;

    (void)rt;
    if (argc < 1 || result == NULL) {
        return -1;
    }
    if (java_object_check(args[0].l)) {
        encoded = java_string_utf8(args[0].l);
    }
    text = encoded != NULL ? encoded : "";
    value = strtol(text, &end, 10);
    if (end == text) {
        free(encoded);
        return -1;
    }
    result->i = (int32_t)value;
    free(encoded);
    return 0;
}

static int native_parse_double(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *text;
    char *end = NULL;

    (void)rt;
    if (argc < 1 || result == NULL) {
        return -1;
    }
    if (java_object_check(args[0].l)) {
        encoded = java_string_utf8(args[0].l);
    }
    text = encoded != NULL ? encoded : "";
    result->d = strtod(text, &end);
    if (end == text) {
        free(encoded);
        return -1;
    }
    free(encoded);
    return 0;
}

static int native_parse_float(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *text;
    char *end = NULL;

    (void)rt;
    if (argc < 1 || result == NULL) {
        return -1;
    }
    if (java_object_check(args[0].l)) {
        encoded = java_string_utf8(args[0].l);
    }
    text = encoded != NULL ? encoded : "";
    result->f = strtof(text, &end);
    if (end == text) {
        free(encoded);
        return -1;
    }
    free(encoded);
    return 0;
}

static int native_float_to_int_bits(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    uint32_t bits;
    float value;

    (void)rt;
    if (argc < 1 || result == NULL) {
        return -1;
    }
    value = args[0].f;
    if (value != value) {
        bits = 0x7fc00000u;
    } else {
        memcpy(&bits, &value, sizeof(bits));
    }
    result->i = (int32_t)bits;
    return 0;
}

static int native_int_bits_to_float(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    uint32_t bits;
    float value;

    (void)rt;
    if (argc < 1 || result == NULL) {
        return -1;
    }
    bits = (uint32_t)args[0].i;
    memcpy(&value, &bits, sizeof(value));
    result->f = value;
    return 0;
}

static int native_double_to_long_bits(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    uint64_t bits;
    double value;

    (void)rt;
    if (argc < 1 || result == NULL) {
        return -1;
    }
    value = args[0].d;
    if (value != value) {
        bits = 0x7ff8000000000000ull;
    } else {
        memcpy(&bits, &value, sizeof(bits));
    }
    result->j = (int64_t)bits;
    return 0;
}

static int native_long_bits_to_double(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    uint64_t bits;
    double value;

    (void)rt;
    if (argc < 1 || result == NULL) {
        return -1;
    }
    bits = (uint64_t)args[0].j;
    memcpy(&value, &bits, sizeof(value));
    result->d = value;
    return 0;
}

static int native_parse_boolean(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *text;

    (void)rt;
    if (argc < 1 || result == NULL) {
        return -1;
    }
    if (java_object_check(args[0].l)) {
        encoded = java_string_utf8(args[0].l);
    }
    text = encoded != NULL ? encoded : "";
    result->i = strcasecmp(text, "true") == 0;
    free(encoded);
    return 0;
}

static JavaObject *boolean_instance(Runtime *rt, int value)
{
    static JavaObject *cached[2];
    JavaObject *object;
    JValue stored;

    value = value != 0;
    if (cached[value] != NULL) {
        return cached[value];
    }
    object = java_object_new(rt, "Ljava/lang/Boolean;");
    if (object == NULL) {
        return NULL;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = value;
    if (java_object_set_field(object, NULL, "value", stored) != 0) {
        return NULL;
    }
    cached[value] = object;
    return object;
}

static int native_boolean_value_of(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *object;

    if (argc < 1 || result == NULL) {
        return -1;
    }
    object = boolean_instance(rt, args[0].i);
    if (object == NULL) {
        return -1;
    }
    fprintf(stderr, "Boolean.valueOf %s\n", args[0].i != 0 ? "true" : "false");
    result->l = object;
    return 0;
}

static int native_boolean_boolean_value(Runtime *rt, const JValue *args, uint32_t argc,
                                         JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "value", &stored);
    result->i = stored.i != 0;
    fprintf(stderr, "Boolean.booleanValue %s\n", result->i != 0 ? "true" : "false");
    return 0;
}

int native_register_string(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Ljava/lang/String;", "charAt", "(I)C", native_string_char_at},
        {"Ljava/lang/String;", "getCharsNoCheck", "(II[CI)V", native_string_get_chars_no_check},
        {"Ljava/lang/String;", "fastSubstring", "(II)Ljava/lang/String;", native_string_fast_substring},
        {"Ljava/lang/String;", "doReplace", "(CC)Ljava/lang/String;", native_string_do_replace},
        {"Ljava/lang/CharSequence;", "toString", "()Ljava/lang/String;", native_string_to_string},
        {"Ljava/lang/StringBuilder;", "<init>", "()V", native_builder_init},
        {"Ljava/lang/StringBuilder;", "<init>", "(I)V", native_builder_init_capacity},
        {"Ljava/lang/StringBuilder;", "<init>", "(Ljava/lang/String;)V", native_builder_init_string},
        {"Ljava/lang/StringBuilder;", "append", "(Ljava/lang/String;)Ljava/lang/StringBuilder;",
         native_builder_append_text},
        {"Ljava/lang/StringBuilder;", "append", "(Ljava/lang/Object;)Ljava/lang/StringBuilder;",
         native_builder_append_text},
        {"Ljava/lang/StringBuilder;", "append", "(C)Ljava/lang/StringBuilder;",
         native_builder_append_char},
        {"Ljava/lang/StringBuilder;", "append", "(I)Ljava/lang/StringBuilder;",
         native_builder_append_int},
        {"Ljava/lang/StringBuilder;", "append", "(D)Ljava/lang/StringBuilder;",
         native_builder_append_double},
        {"Ljava/lang/StringBuilder;", "toString", "()Ljava/lang/String;", native_string_to_string},
        {"Ljava/lang/Integer;", "toString", "(I)Ljava/lang/String;", native_integer_to_string},
        {"Ljava/lang/Integer;", "parseInt", "(Ljava/lang/String;)I", native_parse_int},
        {"Ljava/lang/Double;", "toString", "(D)Ljava/lang/String;", native_double_to_string},
        {"Ljava/lang/Double;", "parseDouble", "(Ljava/lang/String;)D", native_parse_double},
        {"Ljava/lang/Double;", "doubleToLongBits", "(D)J", native_double_to_long_bits},
        {"Ljava/lang/Double;", "longBitsToDouble", "(J)D", native_long_bits_to_double},
        {"Ljava/lang/Float;", "parseFloat", "(Ljava/lang/String;)F", native_parse_float},
        {"Ljava/lang/Float;", "floatToIntBits", "(F)I", native_float_to_int_bits},
        {"Ljava/lang/Float;", "intBitsToFloat", "(I)F", native_int_bits_to_float},
        {"Ljava/lang/Boolean;", "parseBoolean", "(Ljava/lang/String;)Z", native_parse_boolean},
        {"Ljava/lang/Boolean;", "valueOf", "(Z)Ljava/lang/Boolean;", native_boolean_value_of},
        {"Ljava/lang/Boolean;", "booleanValue", "()Z", native_boolean_boolean_value},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
