#include "native_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

int native_register_string(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Ljava/lang/CharSequence;", "toString", "()Ljava/lang/String;", native_string_to_string},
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
        {"Ljava/lang/Float;", "parseFloat", "(Ljava/lang/String;)F", native_parse_float},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
