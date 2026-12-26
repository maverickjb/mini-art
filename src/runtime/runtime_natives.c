#include "art_field.h"
#include "art_method.h"
#include "class_linker.h"
#include "java_object.h"
#include "runtime_natives.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Same construction as Framework native_new_string and interpreter const-string. */
static JavaObject *runtime_new_string(Runtime *rt, const char *text)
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

int native_class_get_enum_constants(Runtime *rt, const JValue *args, uint32_t argc,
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

int native_object_internal_clone(Runtime *rt, const JValue *args, uint32_t argc,
                                 JValue *result)
{
    JavaObject *copy;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    copy = java_object_clone(rt, args[0].l);
    if (copy == NULL) {
        return -1;
    }
    result->l = copy;
    return 0;
}

int native_object_get_class(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

static int throw_class(Runtime *rt, const char *descriptor)
{
    JavaObject *exception = java_object_new(rt, descriptor);

    if (exception != NULL) {
        runtime_set_pending_exception(rt, exception);
    }
    return -1;
}

static int proto_params_equal(const char *proto, JavaObject *types)
{
    int32_t count = 0;
    int width = 0;
    void *data = NULL;
    const char *cursor;
    int32_t i;

    if (proto == NULL || proto[0] != '(') {
        return 0;
    }
    if (types != NULL && java_object_array_data(types, &count, &width, &data) != 0) {
        return 0;
    }
    cursor = proto + 1;
    for (i = 0; i < count; i++) {
        JavaObject *type = ((JavaObject **)data)[i];
        const char *desc = class_linker_descriptor(java_object_represented_class(type));
        size_t len;

        if (desc == NULL) {
            return 0;
        }
        len = strlen(desc);
        if (strncmp(cursor, desc, len) != 0) {
            return 0;
        }
        cursor += len;
    }
    return *cursor == ')';
}

static ArtMethod *find_public_method(Runtime *rt, ArtClass *klass, const char *name,
                                     JavaObject *types)
{
    int depth;

    for (depth = 0; klass != NULL && depth < 32; depth++) {
        uint32_t i;
        uint32_t count = class_linker_method_count(klass);

        for (i = 0; i < count; i++) {
            ArtMethod *method = class_linker_method_at(klass, i);

            if (method != NULL && method->name != NULL && strcmp(method->name, name) == 0 &&
                proto_params_equal(method->proto, types)) {
                return method;
            }
        }
        klass = class_linker_super(klass);
    }
    (void)rt;
    return NULL;
}

int native_class_get_method(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *name;
    ArtClass *klass;
    ArtMethod *found;
    JavaObject *method;
    JValue stored;

    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (java_object_check(args[1].l)) {
        encoded = java_string_utf8(args[1].l);
    }
    name = encoded != NULL ? encoded : "";
    klass = java_object_represented_class(args[0].l);
    found = find_public_method(rt, klass, name, args[2].l);
    if (found == NULL) {
        fprintf(stderr, "Class.getMethod missing %s\n", name);
        free(encoded);
        return throw_class(rt, "Ljava/lang/NoSuchMethodException;");
    }
    method = java_object_new(rt, "Ljava/lang/reflect/Method;");
    if (method == NULL) {
        free(encoded);
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = runtime_new_string(rt, found->name);
    java_object_set_field(method, "Ljava/lang/reflect/Method;", "name", stored);
    stored.l = runtime_new_string(rt, found->proto != NULL ? found->proto : "()V");
    java_object_set_field(method, "Ljava/lang/reflect/Method;", "proto", stored);
    stored.l = args[0].l;
    java_object_set_field(method, "Ljava/lang/reflect/Method;", "declaringClass", stored);
    memset(result, 0, sizeof(*result));
    result->l = method;
    fprintf(stderr, "Class.getMethod %s%s\n", name, found->proto != NULL ? found->proto : "");
    free(encoded);
    return 0;
}

int native_method_invoke(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue name_v;
    JValue proto_v;
    char *name = NULL;
    char *proto = NULL;
    ArtMethod *callee;
    JValue invoke_args[8];
    uint32_t invoke_argc = 1;
    int32_t extra = 0;
    int width = 0;
    void *data = NULL;
    int32_t i;
    JValue returned;

    if (argc < 3 || result == NULL || !java_object_check(args[0].l) ||
        !java_object_check(args[1].l)) {
        return -1;
    }
    memset(&name_v, 0, sizeof(name_v));
    memset(&proto_v, 0, sizeof(proto_v));
    java_object_get_field(args[0].l, "Ljava/lang/reflect/Method;", "name", &name_v);
    java_object_get_field(args[0].l, "Ljava/lang/reflect/Method;", "proto", &proto_v);
    name = java_object_check(name_v.l) ? java_string_utf8(name_v.l) : NULL;
    proto = java_object_check(proto_v.l) ? java_string_utf8(proto_v.l) : NULL;
    if (name == NULL || proto == NULL) {
        free(name);
        free(proto);
        return -1;
    }
    callee = runtime_resolve_virtual(rt, java_object_class(args[1].l), name, proto);
    if (callee == NULL) {
        free(name);
        free(proto);
        return throw_class(rt, "Ljava/lang/NoSuchMethodException;");
    }
    memset(invoke_args, 0, sizeof(invoke_args));
    invoke_args[0].l = args[1].l;
    if (java_object_check(args[2].l) &&
        java_object_array_data(args[2].l, &extra, &width, &data) == 0) {
        for (i = 0; i < extra && invoke_argc < 8; i++) {
            invoke_args[invoke_argc++].l = ((JavaObject **)data)[i];
        }
    }
    memset(&returned, 0, sizeof(returned));
    if (runtime_invoke(rt, callee, invoke_args, &returned) != 0) {
        free(name);
        free(proto);
        return -1;
    }
    *result = returned;
    free(name);
    free(proto);
    return 0;
}

int native_class_get_declared_field(Runtime *rt, const JValue *args, uint32_t argc,
                                    JValue *result)
{
    JavaObject *field;
    JavaObject *name_str;
    char *encoded = NULL;
    const char *name;
    ArtClass *klass;
    ArtField *art;
    JValue stored;
    int32_t modifiers;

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
    klass = java_object_represented_class(args[0].l);
    art = NULL;
    if (klass != NULL) {
        art = class_linker_find_instance(klass, NULL, name);
        if (art == NULL) {
            art = class_linker_find_static(klass, name);
        }
    }
    /* Missing metadata: treat as a public instance field so Unsafe accepts it. */
    modifiers = art != NULL ? (int32_t)art->access_flags : 0x0001;
    name_str = runtime_new_string(rt, name);
    memset(&stored, 0, sizeof(stored));
    stored.l = name_str;
    java_object_set_field(field, "Ljava/lang/reflect/Field;", "name", stored);
    stored.l = args[0].l;
    java_object_set_field(field, "Ljava/lang/reflect/Field;", "declaringClass", stored);
    memset(&stored, 0, sizeof(stored));
    stored.i = modifiers;
    java_object_set_field(field, "Ljava/lang/reflect/Field;", "modifiers", stored);
    memset(result, 0, sizeof(*result));
    result->l = field;
    fprintf(stderr, "Class.getDeclaredField %s flags=0x%x\n", name, (unsigned)modifiers);
    free(encoded);
    return 0;
}

static int descriptor_from_binary_name(const char *binary, char *out, size_t cap)
{
    size_t i;
    size_t len;

    if (binary == NULL || out == NULL) {
        return -1;
    }
    len = strlen(binary);
    if (len + 3 > cap) {
        return -1;
    }
    out[0] = 'L';
    for (i = 0; i < len; i++) {
        out[i + 1] = binary[i] == '.' ? '/' : binary[i];
    }
    out[len + 1] = ';';
    out[len + 2] = '\0';
    return 0;
}

int native_class_for_name(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *binary;
    char descriptor[256];
    ArtClass *klass;
    JavaObject *class_object;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    binary = java_string_utf8(args[0].l);
    if (binary == NULL || descriptor_from_binary_name(binary, descriptor, sizeof(descriptor)) != 0) {
        free(binary);
        return throw_class(rt, "Ljava/lang/ClassNotFoundException;");
    }
    klass = runtime_ensure_class(rt, descriptor);
    free(binary);
    if (klass == NULL) {
        return throw_class(rt, "Ljava/lang/ClassNotFoundException;");
    }
    if (runtime_initialize_class(rt, descriptor) != 0) {
        return -1;
    }
    class_object = runtime_class_object_for(rt, klass);
    if (class_object == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->l = class_object;
    return 0;
}

static ArtField *find_public_field(ArtClass *klass, const char *name)
{
    int depth;

    for (depth = 0; klass != NULL && depth < 32; depth++) {
        ArtField *field = class_linker_find_static(klass, name);

        if (field == NULL) {
            field = class_linker_find_instance(klass, NULL, name);
        }
        if (field != NULL) {
            return field;
        }
        klass = class_linker_super(klass);
    }
    return NULL;
}

static int fill_reflect_field(Runtime *rt, JavaObject *class_object, const char *name,
                              ArtField *art, JValue *result)
{
    JavaObject *field;
    JavaObject *name_str;
    JValue stored;
    int32_t modifiers = art != NULL ? (int32_t)art->access_flags : 0x0001;

    field = java_object_new(rt, "Ljava/lang/reflect/Field;");
    if (field == NULL) {
        return -1;
    }
    name_str = runtime_new_string(rt, name);
    memset(&stored, 0, sizeof(stored));
    stored.l = name_str;
    java_object_set_field(field, "Ljava/lang/reflect/Field;", "name", stored);
    stored.l = class_object;
    java_object_set_field(field, "Ljava/lang/reflect/Field;", "declaringClass", stored);
    memset(&stored, 0, sizeof(stored));
    stored.i = modifiers;
    java_object_set_field(field, "Ljava/lang/reflect/Field;", "modifiers", stored);
    memset(result, 0, sizeof(*result));
    result->l = field;
    return 0;
}

int native_class_get_field(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded = NULL;
    const char *name;
    ArtClass *klass;
    ArtField *art;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (java_object_check(args[1].l)) {
        encoded = java_string_utf8(args[1].l);
    }
    name = encoded != NULL ? encoded : "";
    klass = java_object_represented_class(args[0].l);
    art = find_public_field(klass, name);
    if (art == NULL) {
        free(encoded);
        return throw_class(rt, "Ljava/lang/NoSuchFieldException;");
    }
    if (fill_reflect_field(rt, args[0].l, name, art, result) != 0) {
        free(encoded);
        return -1;
    }
    free(encoded);
    return 0;
}

static int box_int(Runtime *rt, int32_t value, JValue *result)
{
    JavaObject *boxed = java_object_new(rt, "Ljava/lang/Integer;");
    JValue stored;

    if (boxed == NULL) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = value;
    if (java_object_set_field(boxed, "Ljava/lang/Integer;", "value", stored) != 0) {
        return -1;
    }
    result->l = boxed;
    return 0;
}

int native_field_get(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    char *name = NULL;
    ArtClass *klass;
    ArtField *art;
    JValue *slot;

    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, "Ljava/lang/reflect/Field;", "name", &stored) != 0 ||
        !java_object_check(stored.l)) {
        return -1;
    }
    name = java_string_utf8(stored.l);
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, "Ljava/lang/reflect/Field;", "declaringClass", &stored) != 0 ||
        !java_object_check(stored.l)) {
        free(name);
        return -1;
    }
    klass = java_object_represented_class(stored.l);
    art = find_public_field(klass, name != NULL ? name : "");
    free(name);
    if (art == NULL) {
        return throw_class(rt, "Ljava/lang/NoSuchFieldException;");
    }
    memset(result, 0, sizeof(*result));
    slot = class_linker_static_value(art);
    if (slot != NULL) {
        if (art->kind == ART_FIELD_INT) {
            return box_int(rt, slot->i, result);
        }
        if (art->kind == ART_FIELD_OBJECT) {
            result->l = slot->l;
            return 0;
        }
        return -1;
    }
    if (!java_object_check(args[1].l)) {
        return throw_class(rt, "Ljava/lang/IllegalAccessException;");
    }
    if (java_object_get_art_field(args[1].l, art, &stored) != 0) {
        return -1;
    }
    if (art->kind == ART_FIELD_INT) {
        return box_int(rt, stored.i, result);
    }
    if (art->kind == ART_FIELD_OBJECT) {
        result->l = stored.l;
        return 0;
    }
    return -1;
}

int native_class_get_name(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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
    value = runtime_new_string(rt, name);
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

int native_class_is_instance(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *target;
    const char *object_desc;

    if (argc < 2 || result == NULL || rt == NULL || (target = represented_descriptor(args)) == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    if (args[1].l == NULL || !java_object_check(args[1].l)) {
        return 0;
    }
    object_desc = java_object_class(args[1].l);
    result->i = runtime_is_assignable(rt, object_desc, target);
    return 0;
}

int native_class_is_assignable_from(Runtime *rt, const JValue *args, uint32_t argc,
                                    JValue *result)
{
    const char *target;
    const char *source;

    if (argc < 2 || result == NULL || rt == NULL || (target = represented_descriptor(args)) == NULL) {
        return -1;
    }
    if (args[1].l == NULL || !java_object_check(args[1].l)) {
        return -1;
    }
    source = class_linker_descriptor(java_object_represented_class(args[1].l));
    if (source == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = runtime_is_assignable(rt, source, target);
    return 0;
}

int native_class_get_superclass(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *desc;
    const char *super;

    if (argc < 1 || result == NULL || rt == NULL || (desc = represented_descriptor(args)) == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    if (desc[0] == '[') {
        result->l = runtime_class_object(rt, "Ljava/lang/Object;");
        return result->l == NULL ? -1 : 0;
    }
    super = runtime_super_descriptor(rt, desc);
    if (super == NULL) {
        return 0;
    }
    result->l = runtime_class_object(rt, super);
    return result->l == NULL ? -1 : 0;
}

/* Android 9 declares this native. The answer is the InnerClass annotation, not the descriptor. */
int native_class_is_anonymous(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_class_get_enclosing(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_class_get_declaring(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_class_inner_name(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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
    result->l = runtime_new_string(rt, inner);
    return result->l != NULL ? 0 : -1;
}

/* EnclosingMethod is stored on the class. A java.lang.reflect.Method or Constructor
 * is not built from it yet, so this stays null. */
int native_class_enclosing_member(Runtime *rt, const JValue *args, uint32_t argc,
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
int native_identity_hash_code(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_string_fast_substring(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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
    object = runtime_new_string(rt, utf8);
    free(utf8);
    if (object == NULL) {
        return -1;
    }
    result->l = object;
    return 0;
}

int native_string_char_at(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_string_get_chars_no_check(Runtime *rt, const JValue *args, uint32_t argc,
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

int native_string_do_replace(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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
    object = runtime_new_string(rt, utf8);
    free(units);
    free(utf8);
    if (object == NULL) {
        return -1;
    }
    result->l = object;
    return 0;
}

int native_float_to_int_bits(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_int_bits_to_float(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_double_to_long_bits(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_long_bits_to_double(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_weak_reference_get(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_system_arraycopy(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_array_new_instance(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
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

int native_vmstack_get_calling_class_loader(Runtime *rt, const JValue *args, uint32_t argc,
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
