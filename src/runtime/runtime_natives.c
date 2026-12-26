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

static ArtMethod *find_method_on(ArtClass *klass, const char *name, JavaObject *types, int walk)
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
        if (!walk) {
            break;
        }
        klass = class_linker_super(klass);
    }
    return NULL;
}

static int fill_reflect_method(Runtime *rt, JavaObject *class_object, ArtMethod *found,
                               JValue *result)
{
    JavaObject *method;
    JValue stored;

    method = java_object_new(rt, "Ljava/lang/reflect/Method;");
    if (method == NULL) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = runtime_new_string(rt, found->name);
    java_object_set_field(method, "Ljava/lang/reflect/Method;", "name", stored);
    stored.l = runtime_new_string(rt, found->proto != NULL ? found->proto : "()V");
    java_object_set_field(method, "Ljava/lang/reflect/Method;", "proto", stored);
    stored.l = class_object;
    java_object_set_field(method, "Ljava/lang/reflect/Method;", "declaringClass", stored);
    memset(result, 0, sizeof(*result));
    result->l = method;
    return 0;
}

static int lookup_method(Runtime *rt, const JValue *args, uint32_t argc, JValue *result, int walk)
{
    char *encoded = NULL;
    const char *name;
    ArtClass *klass;
    ArtMethod *found;

    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (java_object_check(args[1].l)) {
        encoded = java_string_utf8(args[1].l);
    }
    name = encoded != NULL ? encoded : "";
    klass = java_object_represented_class(args[0].l);
    found = find_method_on(klass, name, args[2].l, walk);
    if (found == NULL) {
        fprintf(stderr, "Class.getMethod missing %s\n", name);
        free(encoded);
        return throw_class(rt, "Ljava/lang/NoSuchMethodException;");
    }
    if (fill_reflect_method(rt, args[0].l, found, result) != 0) {
        free(encoded);
        return -1;
    }
    fprintf(stderr, "Class.getMethod %s%s\n", name, found->proto != NULL ? found->proto : "");
    free(encoded);
    return 0;
}

int native_class_get_method(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    return lookup_method(rt, args, argc, result, 1);
}

int native_class_get_declared_method(Runtime *rt, const JValue *args, uint32_t argc,
                                     JValue *result)
{
    return lookup_method(rt, args, argc, result, 0);
}

int native_method_invoke(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue name_v;
    JValue proto_v;
    JValue class_v;
    char *name = NULL;
    char *proto = NULL;
    ArtMethod *callee;
    JValue invoke_args[8];
    uint32_t invoke_argc = 0;
    int32_t extra = 0;
    int width = 0;
    void *data = NULL;
    int32_t i;
    JValue returned;
    int is_static;
    const char *owner;

    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&name_v, 0, sizeof(name_v));
    memset(&proto_v, 0, sizeof(proto_v));
    memset(&class_v, 0, sizeof(class_v));
    java_object_get_field(args[0].l, "Ljava/lang/reflect/Method;", "name", &name_v);
    java_object_get_field(args[0].l, "Ljava/lang/reflect/Method;", "proto", &proto_v);
    java_object_get_field(args[0].l, "Ljava/lang/reflect/Method;", "declaringClass", &class_v);
    name = java_object_check(name_v.l) ? java_string_utf8(name_v.l) : NULL;
    proto = java_object_check(proto_v.l) ? java_string_utf8(proto_v.l) : NULL;
    if (name == NULL || proto == NULL) {
        free(name);
        free(proto);
        return -1;
    }
    is_static = !java_object_check(args[1].l);
    if (is_static) {
        owner = java_object_check(class_v.l)
                    ? class_linker_descriptor(java_object_represented_class(class_v.l))
                    : NULL;
        callee = owner != NULL ? runtime_resolve_virtual(rt, owner, name, proto) : NULL;
    } else {
        callee = runtime_resolve_virtual(rt, java_object_class(args[1].l), name, proto);
    }
    if (callee == NULL) {
        free(name);
        free(proto);
        return throw_class(rt, "Ljava/lang/NoSuchMethodException;");
    }
    memset(invoke_args, 0, sizeof(invoke_args));
    if (!is_static) {
        invoke_args[invoke_argc++].l = args[1].l;
    }
    if (java_object_check(args[2].l) &&
        java_object_array_data(args[2].l, &extra, &width, &data) == 0) {
        for (i = 0; i < extra && invoke_argc < 8; i++) {
            invoke_args[invoke_argc++].l = ((JavaObject **)data)[i];
        }
    }
    memset(&returned, 0, sizeof(returned));
    /* Keep a pending exception so the Java caller can catch it. */
    if (art_method_is_abstract(callee)) {
        free(name);
        free(proto);
        return -1;
    }
    if (art_method_is_native(callee)) {
        ArtNativeFn fn = art_method_native(callee);

        if (fn == NULL || fn(rt, invoke_args, invoke_argc, &returned) != 0) {
            free(name);
            free(proto);
            return -1;
        }
    } else if (interpreter_invoke(rt, callee, invoke_args, &returned) != 0) {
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
    const char *desc;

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
    desc = class_linker_descriptor(klass);
    if (desc != NULL && runtime_initialize_class(rt, desc) != 0) {
        free(name);
        return -1;
    }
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

int native_class_has_inner(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const ArtClass *klass;

    (void)rt;
    if (argc < 1 || result == NULL || (klass = represented_class(args)) == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = class_linker_has_inner_class(klass);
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

int native_class_enclosing_member(Runtime *rt, const JValue *args, uint32_t argc,
                                  JValue *result)
{
    const ArtClass *klass;
    const char *desc;
    const char *owner;
    const char *name;
    const char *proto;
    ArtClass *owner_class;
    ArtMethod *found;
    JavaObject *class_object;

    if (argc < 1 || result == NULL || (klass = represented_class(args)) == NULL) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    desc = class_linker_descriptor(klass);
    if (!class_linker_has_enclosing_method(klass)) {
        fprintf(stderr, "Class.getEnclosingMethod/Constructor %s null\n",
                desc != NULL ? desc : "?");
        return 0;
    }
    owner = class_linker_enclosing_method_class(klass);
    name = class_linker_enclosing_method_name(klass);
    proto = class_linker_enclosing_method_proto(klass);
    if (owner == NULL || name == NULL || proto == NULL) {
        return 0;
    }
    /* Constructor metadata stays unimplemented until java.lang.reflect.Constructor exists. */
    if (strcmp(name, "<init>") == 0) {
        fprintf(stderr, "Class.getEnclosingConstructor %s unimplemented\n",
                desc != NULL ? desc : "?");
        return 0;
    }
    owner_class = runtime_ensure_class(rt, owner);
    found = class_linker_find_declared(owner_class, name, proto);
    if (found == NULL) {
        return 0;
    }
    class_object = runtime_class_object(rt, owner);
    if (class_object == NULL || fill_reflect_method(rt, class_object, found, result) != 0) {
        return -1;
    }
    fprintf(stderr, "Class.getEnclosingMethod %s %s->%s%s\n", desc != NULL ? desc : "?", owner,
            name, proto);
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
