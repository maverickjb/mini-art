#include "class_linker.h"

#include "art_field.h"
#include "art_method.h"
#include "java_object.h"
#include "runtime_internal.h"

#include <stdlib.h>
#include <string.h>

enum { ACC_NATIVE = 0x0100, ACC_ABSTRACT = 0x0400 };

#define CLASS_BUCKETS 1024

enum {
    CLASS_KIND_STUB = 0,
    CLASS_KIND_DEX = 1
};

enum {
    CLASS_INIT_NONE = 0,
    CLASS_INIT_RUNNING = 1,
    CLASS_INIT_DONE = 2,
    CLASS_INIT_FAILED = 3
};

/* methods[i], static_fields[i], own_instance_fields[i] and instance_fields[i]
 * are pointers to independently allocated nodes. static_fields[i] describes
 * static_values[i]. own_instance_fields are this class's DEX instance fields;
 * instance_fields is the flattened layout for objects (super fields then own)
 * and shares those same nodes. init_state is NONE, RUNNING while this
 * initialization is already on the stack, DONE, or FAILED. load_state is
 * UNLOADED, LOADING, LOADED, or ERROR and is independent of init_state. */
struct ArtClass {
    DexFile *dex;
    const char *descriptor;
    const char *superclass;
    ArtClass *super;
    const char **interfaces;
    ArtClass **interface_classes;
    uint32_t interface_count;
    ArtMethod **methods;
    uint32_t methods_count;
    ArtField **static_fields;
    JValue *static_values;
    struct DexEncodedValue *static_initial;
    uint32_t static_count;
    ArtField **own_instance_fields;
    uint32_t own_instance_count;
    ArtField **instance_fields;
    uint32_t instance_field_count;
    int instances_flat;
    int init_state;
    ClassLoadState load_state;
    ArtClassInitFn native_clinit;
    int kind;
    int super_unknown;
    int descriptor_owned;
    JavaObject *class_object;
    int has_inner_class;
    const char *inner_name;
    const char *enclosing_class;
    int has_enclosing_method;
    const char *enclosing_method_class;
    const char *enclosing_method_name;
    const char *enclosing_method_proto;
    ArtClass *next;
};

struct ClassNode {
    ArtClass *klass;
    struct ClassNode *next;
};

struct ClassLinker {
    Runtime *runtime;
    ArtClass *all;
    struct ClassNode *buckets[CLASS_BUCKETS];
};

struct LoadState {
    ClassLinker *linker;
    DexFile *dex;
    int failed;
};

static void free_method_node(ArtMethod *method)
{
    if (method == NULL) {
        return;
    }
    if (method->names_owned) {
        free((char *)method->name);
        free((char *)method->proto);
    }
    free(method);
}

static void free_class_members(ArtClass *klass)
{
    uint32_t i;

    if (klass == NULL) {
        return;
    }
    if (klass->methods != NULL) {
        for (i = 0; i < klass->methods_count; i++) {
            free_method_node(klass->methods[i]);
        }
        free(klass->methods);
        klass->methods = NULL;
        klass->methods_count = 0;
    }
    if (klass->static_fields != NULL) {
        for (i = 0; i < klass->static_count; i++) {
            free(klass->static_fields[i]);
        }
        free(klass->static_fields);
        klass->static_fields = NULL;
    }
    free(klass->static_values);
    free(klass->static_initial);
    klass->static_values = NULL;
    klass->static_initial = NULL;
    klass->static_count = 0;
    if (klass->own_instance_fields != NULL) {
        for (i = 0; i < klass->own_instance_count; i++) {
            free(klass->own_instance_fields[i]);
        }
        free(klass->own_instance_fields);
        klass->own_instance_fields = NULL;
        klass->own_instance_count = 0;
    }
    /* Flattened instance_fields shares nodes with super and own fields. */
    free(klass->instance_fields);
    klass->instance_fields = NULL;
    klass->instance_field_count = 0;
    klass->instances_flat = 0;
    /* Interface descriptors are borrowed from the defining DEX. */
    free(klass->interfaces);
    klass->interfaces = NULL;
    free(klass->interface_classes);
    klass->interface_classes = NULL;
    klass->interface_count = 0;
    klass->dex = NULL;
    if (klass->descriptor_owned) {
        free((char *)klass->descriptor);
        klass->descriptor_owned = 0;
    }
}

static ArtMethod *new_method_node(ArtClass *klass)
{
    ArtMethod *method = calloc(1, sizeof(*method));

    if (method == NULL) {
        return NULL;
    }
    method->declaring = klass;
    return method;
}

static int append_method_node(ArtClass *klass, ArtMethod *method)
{
    ArtMethod **grown;

    grown = realloc(klass->methods, (klass->methods_count + 1) * sizeof(*grown));
    if (grown == NULL) {
        return -1;
    }
    klass->methods = grown;
    klass->methods[klass->methods_count++] = method;
    return 0;
}

static ArtField *new_field_node(ArtClass *klass, const char *owner, const char *name,
                                const char *type, uint32_t access_flags, uint32_t slot, int kind)
{
    ArtField *field = calloc(1, sizeof(*field));

    if (field == NULL) {
        return NULL;
    }
    field->declaring = klass;
    field->owner = owner;
    field->name = name;
    field->type = type;
    field->access_flags = access_flags;
    field->slot = slot;
    field->kind = kind;
    return field;
}

ClassLinker *class_linker_create(Runtime *rt)
{
    ClassLinker *linker = calloc(1, sizeof(*linker));
    if (linker == NULL) {
        return NULL;
    }
    linker->runtime = rt;
    return linker;
}

void class_linker_destroy(ClassLinker *linker)
{
    size_t i;

    if (linker == NULL) {
        return;
    }
    for (i = 0; i < CLASS_BUCKETS; i++) {
        while (linker->buckets[i] != NULL) {
            struct ClassNode *next = linker->buckets[i]->next;
            free(linker->buckets[i]);
            linker->buckets[i] = next;
        }
    }
    while (linker->all != NULL) {
        ArtClass *next = linker->all->next;

        free_class_members(linker->all);
        free(linker->all);
        linker->all = next;
    }
    free(linker);
}

static unsigned hash_descriptor(const char *descriptor)
{
    unsigned hash = 5381;

    while (*descriptor != '\0') {
        hash = hash * 33u + (unsigned char)*descriptor++;
    }
    return hash;
}

ArtClass *class_linker_find(const ClassLinker *linker, const char *descriptor)
{
    struct ClassNode *node;

    if (linker == NULL || descriptor == NULL) {
        return NULL;
    }
    for (node = linker->buckets[hash_descriptor(descriptor) % CLASS_BUCKETS]; node != NULL;
         node = node->next) {
        if (strcmp(node->klass->descriptor, descriptor) == 0) {
            return node->klass;
        }
    }
    return NULL;
}

ClassLoadState class_linker_load_state(const ArtClass *klass)
{
    if (klass == NULL) {
        return CLASS_LOAD_UNLOADED;
    }
    return klass->load_state;
}

static ArtClass *create_class(ClassLinker *linker, const char *descriptor, const char *superclass,
                              DexFile *dex, const struct DexField *statics,
                              uint32_t static_count, const struct DexField *instances,
                              uint32_t instance_count, const struct DexDeclaredMethod *methods,
                              uint32_t method_count, int kind);
static int descriptor_ok(const char *descriptor)
{
    if (descriptor == NULL || descriptor[0] == '\0') {
        return 0;
    }
    while (*descriptor == '[') {
        descriptor++;
    }
    if (descriptor[0] == '\0') {
        return 0;
    }
    if (strchr("BCDFIJSZV", descriptor[0]) != NULL) {
        return descriptor[1] == '\0';
    }
    if (descriptor[0] != 'L' || descriptor[1] == ';') {
        return 0;
    }
    return descriptor[strlen(descriptor) - 1] == ';';
}

static int primitive_descriptor(const char *descriptor)
{
    return descriptor[1] == '\0' && strchr("BCDFIJSZV", descriptor[0]) != NULL;
}

static int array_descriptor(const char *descriptor)
{
    return descriptor != NULL && descriptor[0] == '[';
}

ArtClass *class_linker_ensure(ClassLinker *linker, const char *descriptor)
{
    ArtClass *klass;
    ArtClass *parent;
    const char *super_name;
    char *owned;

    if (linker == NULL || !descriptor_ok(descriptor)) {
        return NULL;
    }
    klass = class_linker_find(linker, descriptor);
    if (klass != NULL) {
        if (klass->super == NULL && klass->superclass != NULL) {
            parent = class_linker_ensure(linker, klass->superclass);
            if (parent != NULL) {
                klass->super = parent;
            }
        }
        return klass;
    }
    if (primitive_descriptor(descriptor) || strcmp(descriptor, "Ljava/lang/Object;") == 0) {
        super_name = NULL;
    } else if (array_descriptor(descriptor)) {
        if (class_linker_ensure(linker, descriptor + 1) == NULL) {
            return NULL;
        }
        super_name = "Ljava/lang/Object;";
    } else {
        /* Stubs default to Object; real supers come from framework.dex after load. */
        super_name = "Ljava/lang/Object;";
    }
    owned = strdup(descriptor);
    if (owned == NULL) {
        return NULL;
    }
    klass = create_class(linker, owned, super_name, NULL, NULL, 0, NULL, 0, NULL, 0, CLASS_KIND_STUB);
    if (klass == NULL) {
        free(owned);
        return NULL;
    }
    klass->descriptor_owned = 1;
    if (super_name != NULL) {
        parent = class_linker_ensure(linker, super_name);
        if (parent == NULL) {
            return NULL;
        }
        klass->super = parent;
    }
    return klass;
}

ArtClass *class_linker_super(const ArtClass *klass)
{
    if (klass == NULL) {
        return NULL;
    }
    return klass->super;
}

JavaObject *class_linker_class_object(const ArtClass *klass)
{
    if (klass == NULL) {
        return NULL;
    }
    return klass->class_object;
}

void class_linker_set_class_object(ArtClass *klass, JavaObject *object)
{
    if (klass != NULL) {
        klass->class_object = object;
    }
}

DexFile *class_linker_defining_dex(const ArtClass *klass)
{
    return klass != NULL ? klass->dex : NULL;
}

uint32_t class_linker_interface_count(const ArtClass *klass)
{
    return klass != NULL ? klass->interface_count : 0;
}

const char *class_linker_interface_at(const ArtClass *klass, uint32_t index)
{
    if (klass == NULL || index >= klass->interface_count) {
        return NULL;
    }
    return klass->interfaces[index];
}

ArtClass *class_linker_interface_class_at(const ArtClass *klass, uint32_t index)
{
    if (klass == NULL || klass->interface_classes == NULL || index >= klass->interface_count) {
        return NULL;
    }
    return klass->interface_classes[index];
}

const char *class_linker_descriptor(const ArtClass *klass)
{
    if (klass == NULL) {
        return NULL;
    }
    return klass->descriptor;
}

int class_linker_is_anonymous(const ArtClass *klass)
{
    return klass != NULL && klass->has_inner_class && klass->inner_name == NULL;
}

const char *class_linker_enclosing_class(const ArtClass *klass)
{
    if (klass == NULL) {
        return NULL;
    }
    if (klass->enclosing_class != NULL) {
        return klass->enclosing_class;
    }
    return klass->enclosing_method_class;
}

const char *class_linker_declaring_class(const ArtClass *klass)
{
    if (klass == NULL || !klass->has_inner_class || klass->inner_name == NULL) {
        return NULL;
    }
    return klass->enclosing_class;
}

const char *class_linker_inner_name(const ArtClass *klass)
{
    if (klass == NULL) {
        return NULL;
    }
    return klass->inner_name;
}

uint32_t class_linker_method_count(const ArtClass *klass)
{
    return klass != NULL ? klass->methods_count : 0;
}

ArtMethod *class_linker_method_at(const ArtClass *klass, uint32_t index)
{
    if (klass == NULL || index >= klass->methods_count) {
        return NULL;
    }
    return klass->methods[index];
}

ArtMethod *class_linker_find_declared(const ArtClass *klass, const char *name, const char *proto)
{
    uint32_t i;

    if (klass == NULL || name == NULL || proto == NULL) {
        return NULL;
    }
    for (i = 0; i < klass->methods_count; i++) {
        ArtMethod *method = klass->methods[i];
        if (method != NULL && method->name != NULL && strcmp(method->name, name) == 0 &&
            method->proto != NULL && strcmp(method->proto, proto) == 0) {
            return method;
        }
    }
    return NULL;
}

static ArtMethodKind kind_from_dex(uint32_t access_flags, uint32_t code_off)
{
    /* A code_item is a Java body even if flags also claim native or abstract. */
    if (code_off != 0) {
        return METHOD_KIND_DEX;
    }
    if ((access_flags & ACC_NATIVE) != 0) {
        return METHOD_KIND_NATIVE;
    }
    if ((access_flags & ACC_ABSTRACT) != 0) {
        return METHOD_KIND_ABSTRACT;
    }
    return METHOD_KIND_DEX;
}

static void apply_dex_declaration(ArtMethod *method, ArtClass *klass, DexFile *dex,
                                  uint32_t method_idx, uint32_t access_flags, uint32_t code_off,
                                  const char *name, const char *proto)
{
    method->declaring = klass;
    method->dex = dex;
    method->method_idx = method_idx;
    method->access_flags = access_flags;
    method->code_off = code_off;
    method->kind = kind_from_dex(access_flags, code_off);
    if (method->names_owned) {
        free((char *)method->name);
        free((char *)method->proto);
        method->names_owned = 0;
    }
    method->name = name;
    method->proto = proto;
    /* Keep a C binding only when the DEX declaration is still native and has
     * no body. Any other reinstall drops a previous host binding. */
    if (method->kind != METHOD_KIND_NATIVE) {
        method->native_fn = NULL;
    }
}

ArtMethod *class_linker_install_dex_method(ArtClass *klass, DexFile *dex, uint32_t method_idx,
                                           uint32_t access_flags, uint32_t code_off)
{
    const char *class_desc = NULL;
    const char *name = NULL;
    const char *proto = NULL;
    ArtMethod *method;

    if (klass == NULL || dex == NULL || klass->descriptor == NULL) {
        return NULL;
    }
    if (dex_file_method_at(dex, method_idx, &class_desc, &name, &proto) != 0) {
        return NULL;
    }
    if (class_desc == NULL || strcmp(class_desc, klass->descriptor) != 0) {
        return NULL;
    }
    method = class_linker_find_declared(klass, name, proto);
    if (method != NULL) {
        apply_dex_declaration(method, klass, dex, method_idx, access_flags, code_off, name, proto);
        return method;
    }
    method = new_method_node(klass);
    if (method == NULL) {
        return NULL;
    }
    apply_dex_declaration(method, klass, dex, method_idx, access_flags, code_off, name, proto);
    if (append_method_node(klass, method) != 0) {
        free_method_node(method);
        return NULL;
    }
    return method;
}

ArtMethod *class_linker_bind_native(ClassLinker *linker, const char *descriptor, const char *name,
                                    const char *proto, ArtNativeFn fn)
{
    ArtClass *klass;
    ArtMethod *method;

    if (linker == NULL || descriptor == NULL || name == NULL || proto == NULL || fn == NULL) {
        return NULL;
    }
    klass = class_linker_ensure(linker, descriptor);
    if (klass == NULL) {
        return NULL;
    }
    method = class_linker_find_declared(klass, name, proto);
    if (method != NULL && method->code_off != 0) {
        /* DEX body wins over a host native on the same declaration. */
        return method;
    }
    if (method != NULL && method->kind == METHOD_KIND_ABSTRACT) {
        /* Abstract declarations stay abstract; a C function is not installed. */
        return method;
    }
    if (method == NULL) {
        method = new_method_node(klass);
        if (method == NULL) {
            return NULL;
        }
        method->name = strdup(name);
        method->proto = strdup(proto);
        if (method->name == NULL || method->proto == NULL) {
            method->names_owned = 1;
            free_method_node(method);
            return NULL;
        }
        method->names_owned = 1;
        method->kind = METHOD_KIND_RUNTIME;
        if (append_method_node(klass, method) != 0) {
            free_method_node(method);
            return NULL;
        }
    }
    /* Binding records the C implementation. It does not rewrite a DEX
     * declaration into ACC_NATIVE or METHOD_KIND_NATIVE. */
    method->declaring = klass;
    method->native_fn = fn;
    return method;
}

static int append_static_field(ArtClass *klass, ArtField *field, JValue value,
                               struct DexEncodedValue initial)
{
    ArtField **fields;
    JValue *values;
    struct DexEncodedValue *encoded;
    uint32_t count = klass->static_count + 1;

    fields = realloc(klass->static_fields, count * sizeof(*fields));
    if (fields == NULL) {
        return -1;
    }
    klass->static_fields = fields;
    values = realloc(klass->static_values, count * sizeof(*values));
    if (values == NULL) {
        return -1;
    }
    klass->static_values = values;
    encoded = realloc(klass->static_initial, count * sizeof(*encoded));
    if (encoded == NULL) {
        return -1;
    }
    klass->static_initial = encoded;
    field->slot = klass->static_count;
    klass->static_fields[klass->static_count] = field;
    klass->static_values[klass->static_count] = value;
    klass->static_initial[klass->static_count] = initial;
    klass->static_count = count;
    return 0;
}

static int fill_statics(ArtClass *klass, const struct DexField *statics, uint32_t count)
{
    uint32_t i;

    for (i = 0; i < count; i++) {
        ArtField *field = class_linker_find_static(klass, statics[i].name);
        JValue value;
        struct DexEncodedValue initial = statics[i].value;

        memset(&value, 0, sizeof(value));
        if (statics[i].kind == ART_FIELD_INT && statics[i].value.kind == DEX_ENCODED_INT) {
            value.i = statics[i].value.i;
        } else if (statics[i].kind == ART_FIELD_WIDE && statics[i].value.kind == DEX_ENCODED_WIDE) {
            value.j = statics[i].value.j;
        }
        if (field != NULL) {
            field->owner = klass->descriptor;
            field->name = statics[i].name;
            field->type = statics[i].type;
            field->access_flags = statics[i].access_flags;
            field->kind = statics[i].kind;
            klass->static_values[field->slot] = value;
            klass->static_initial[field->slot] = initial;
            continue;
        }
        field = new_field_node(klass, klass->descriptor, statics[i].name, statics[i].type,
                               statics[i].access_flags, klass->static_count, statics[i].kind);
        if (field == NULL || append_static_field(klass, field, value, initial) != 0) {
            free(field);
            return -1;
        }
    }
    return 0;
}

ArtField *class_linker_find_static(ArtClass *klass, const char *name)
{
    uint32_t i;

    if (klass == NULL || name == NULL) {
        return NULL;
    }
    for (i = 0; i < klass->static_count; i++) {
        ArtField *field = klass->static_fields[i];

        if (field != NULL && field->name != NULL && strcmp(field->name, name) == 0) {
            return field;
        }
    }
    return NULL;
}

ArtField *class_linker_find_static_type(ArtClass *klass, const char *type)
{
    uint32_t i;

    if (klass == NULL || type == NULL) {
        return NULL;
    }
    for (i = 0; i < klass->static_count; i++) {
        ArtField *field = klass->static_fields[i];

        if (field != NULL && field->type != NULL && strcmp(field->type, type) == 0) {
            return field;
        }
    }
    return NULL;
}

static ArtField *find_own_instance_field(ArtClass *klass, const char *name)
{
    uint32_t i;

    if (klass == NULL || name == NULL) {
        return NULL;
    }
    for (i = 0; i < klass->own_instance_count; i++) {
        ArtField *field = klass->own_instance_fields[i];

        if (field != NULL && field->name != NULL && strcmp(field->name, name) == 0) {
            return field;
        }
    }
    return NULL;
}

static int fill_own_instance_fields(ArtClass *klass, const struct DexField *instances,
                                    uint32_t count)
{
    uint32_t i;

    if (klass == NULL) {
        return -1;
    }
    for (i = 0; i < count; i++) {
        ArtField *field = find_own_instance_field(klass, instances[i].name);
        ArtField **grown;

        if (field != NULL) {
            field->owner = klass->descriptor;
            field->name = instances[i].name;
            field->type = instances[i].type;
            field->access_flags = instances[i].access_flags;
            field->kind = instances[i].kind;
            continue;
        }
        field = new_field_node(klass, klass->descriptor, instances[i].name, instances[i].type,
                               instances[i].access_flags, klass->own_instance_count,
                               instances[i].kind);
        if (field == NULL) {
            return -1;
        }
        grown = realloc(klass->own_instance_fields,
                        (klass->own_instance_count + 1) * sizeof(*grown));
        if (grown == NULL) {
            free(field);
            return -1;
        }
        klass->own_instance_fields = grown;
        klass->own_instance_fields[klass->own_instance_count++] = field;
        klass->instances_flat = 0;
        free(klass->instance_fields);
        klass->instance_fields = NULL;
        klass->instance_field_count = 0;
    }
    return 0;
}

static int flatten_instance_fields(ArtClass *klass)
{
    ArtClass *super = NULL;
    ArtField **fields = NULL;
    uint32_t super_count = 0;
    uint32_t total;
    uint32_t i;

    if (klass == NULL) {
        return -1;
    }
    if (klass->instances_flat) {
        return 0;
    }
    if (klass->superclass != NULL) {
        super = klass->super;
        if (super == NULL) {
            return -1;
        }
        if (flatten_instance_fields(super) != 0) {
            return -1;
        }
        super_count = super->instance_field_count;
    }
    total = super_count + klass->own_instance_count;
    if (total > 0) {
        fields = calloc(total, sizeof(*fields));
        if (fields == NULL) {
            return -1;
        }
        for (i = 0; i < super_count; i++) {
            fields[i] = super->instance_fields[i];
        }
        for (i = 0; i < klass->own_instance_count; i++) {
            fields[super_count + i] = klass->own_instance_fields[i];
            if (fields[super_count + i] != NULL) {
                fields[super_count + i]->slot = super_count + i;
            }
        }
    }
    free(klass->instance_fields);
    klass->instance_fields = fields;
    klass->instance_field_count = total;
    klass->instances_flat = 1;
    return 0;
}

uint32_t class_linker_instance_field_count(ArtClass *klass)
{
    if (klass == NULL || flatten_instance_fields(klass) != 0) {
        return 0;
    }
    return klass->instance_field_count;
}

ArtField *class_linker_find_instance(ArtClass *klass, const char *owner, const char *name)
{
    uint32_t i;

    if (klass == NULL || name == NULL || flatten_instance_fields(klass) != 0) {
        return NULL;
    }
    for (i = 0; i < klass->instance_field_count; i++) {
        ArtField *field = klass->instance_fields[i];

        if (field == NULL || field->name == NULL || strcmp(field->name, name) != 0) {
            continue;
        }
        if (owner == NULL || (field->owner != NULL && strcmp(field->owner, owner) == 0)) {
            return field;
        }
    }
    return NULL;
}

ArtField *class_linker_define_instance(ArtClass *klass, const char *owner, const char *name,
                                       const char *type, int kind)
{
    ArtField **fields;
    ArtField *existing;
    ArtField *field;
    uint32_t count;
    const char *field_owner;

    if (klass == NULL || name == NULL) {
        return NULL;
    }
    existing = class_linker_find_instance(klass, owner, name);
    if (existing != NULL) {
        return existing;
    }
    if (flatten_instance_fields(klass) != 0) {
        return NULL;
    }
    field_owner = owner != NULL ? owner : klass->descriptor;
    field = new_field_node(klass, field_owner, name, type != NULL ? type : "Ljava/lang/Object;", 0,
                           klass->instance_field_count, kind);
    if (field == NULL) {
        return NULL;
    }
    count = klass->instance_field_count + 1;
    fields = realloc(klass->instance_fields, count * sizeof(*fields));
    if (fields == NULL) {
        free(field);
        return NULL;
    }
    klass->instance_fields = fields;
    klass->instance_fields[count - 1] = field;
    klass->instance_field_count = count;
    klass->instances_flat = 1;
    return field;
}

JValue *class_linker_static_value(ArtField *field)
{
    ArtClass *klass;

    if (field == NULL || field->declaring == NULL) {
        return NULL;
    }
    klass = field->declaring;
    if (klass->static_fields == NULL || field->slot >= klass->static_count ||
        klass->static_fields[field->slot] != field) {
        return NULL;
    }
    return &klass->static_values[field->slot];
}

int class_linker_init_status(const ArtClass *klass)
{
    if (klass == NULL || klass->init_state == CLASS_INIT_FAILED) {
        return -1;
    }
    if (klass->init_state == CLASS_INIT_NONE) {
        return 0;
    }
    return 1;
}

int class_linker_begin_init(ArtClass *klass)
{
    if (klass == NULL) {
        return -1;
    }
    if (klass->init_state == CLASS_INIT_FAILED) {
        return -1;
    }
    if (klass->init_state == CLASS_INIT_DONE || klass->init_state == CLASS_INIT_RUNNING) {
        return 1;
    }
    klass->init_state = CLASS_INIT_RUNNING;
    return 0;
}

void class_linker_finish_init(ArtClass *klass, int ok)
{
    if (klass == NULL || klass->init_state != CLASS_INIT_RUNNING) {
        return;
    }
    klass->init_state = ok ? CLASS_INIT_DONE : CLASS_INIT_FAILED;
}

int class_linker_set_native_clinit(ClassLinker *linker, const char *descriptor, ArtClassInitFn fn)
{
    ArtClass *klass;

    if (linker == NULL || descriptor == NULL || fn == NULL) {
        return -1;
    }
    klass = class_linker_find(linker, descriptor);
    if (klass == NULL) {
        return -1;
    }
    klass->native_clinit = fn;
    return 0;
}

ArtClassInitFn class_linker_native_clinit(const ArtClass *klass)
{
    if (klass == NULL) {
        return NULL;
    }
    return klass->native_clinit;
}

static int insert_class(ClassLinker *linker, ArtClass *klass)
{
    unsigned bucket = hash_descriptor(klass->descriptor) % CLASS_BUCKETS;
    struct ClassNode *node = calloc(1, sizeof(*node));

    if (node == NULL) {
        return -1;
    }
    node->klass = klass;
    node->next = linker->buckets[bucket];
    linker->buckets[bucket] = node;
    klass->next = linker->all;
    linker->all = klass;
    return 0;
}

struct InterfaceCollect {
    const char **items;
    uint32_t count;
    uint32_t capacity;
    int failed;
};

static int collect_interface(void *user, const char *iface)
{
    struct InterfaceCollect *collect = user;
    const char **grown;
    uint32_t capacity;

    if (iface == NULL) {
        collect->failed = 1;
        return 1;
    }
    if (collect->count == collect->capacity) {
        capacity = collect->capacity == 0 ? 4 : collect->capacity * 2;
        grown = realloc(collect->items, capacity * sizeof(*grown));
        if (grown == NULL) {
            collect->failed = 1;
            return 1;
        }
        collect->items = grown;
        collect->capacity = capacity;
    }
    collect->items[collect->count++] = iface;
    return 0;
}

static int link_interfaces(ArtClass *klass, DexFile *dex)
{
    struct InterfaceCollect collect;
    int found;

    if (klass == NULL) {
        return -1;
    }
    free(klass->interfaces);
    klass->interfaces = NULL;
    free(klass->interface_classes);
    klass->interface_classes = NULL;
    klass->interface_count = 0;
    klass->dex = dex;
    if (dex == NULL || klass->descriptor == NULL) {
        return 0;
    }
    memset(&collect, 0, sizeof(collect));
    found = dex_file_visit_interfaces(dex, klass->descriptor, collect_interface, &collect);
    if (found < 0 || collect.failed) {
        free(collect.items);
        return -1;
    }
    klass->interfaces = collect.items;
    klass->interface_count = collect.count;
    return 0;
}

static int alloc_interface_classes(ArtClass *klass)
{
    if (klass == NULL) {
        return -1;
    }
    if (klass->interface_count == 0 || klass->interface_classes != NULL) {
        return 0;
    }
    klass->interface_classes = calloc(klass->interface_count, sizeof(*klass->interface_classes));
    return klass->interface_classes == NULL ? -1 : 0;
}

static int fill_methods(ArtClass *klass, DexFile *dex, const struct DexDeclaredMethod *methods,
                        uint32_t method_count)
{
    uint32_t i;

    /* Install each DEX method once. Existing nodes keep their addresses so
     * DexCache and frames can retain the pointers. */
    for (i = 0; i < method_count; i++) {
        if (class_linker_install_dex_method(klass, dex, methods[i].method_idx,
                                            methods[i].access_flags, methods[i].code_off) == NULL) {
            return -1;
        }
    }
    return 0;
}

static ArtClass *create_class(ClassLinker *linker, const char *descriptor, const char *superclass,
                              DexFile *dex, const struct DexField *statics,
                              uint32_t static_count, const struct DexField *instances,
                              uint32_t instance_count, const struct DexDeclaredMethod *methods,
                              uint32_t method_count, int kind)
{
    ArtClass *klass;

    klass = calloc(1, sizeof(*klass));
    if (klass == NULL) {
        return NULL;
    }
    klass->descriptor = descriptor;
    klass->superclass = superclass;
    klass->kind = kind;
    klass->dex = dex;
    /* Primitive and array classes are complete when created. Stubs and newly
     * defined DEX classes stay UNLOADED until eager load finishes linking. */
    if (primitive_descriptor(descriptor)) {
        klass->load_state = CLASS_LOAD_LOADED;
    } else if (array_descriptor(descriptor)) {
        klass->load_state = CLASS_LOAD_LOADED;
    } else {
        klass->load_state = CLASS_LOAD_UNLOADED;
    }
    if (fill_methods(klass, dex, methods, method_count) != 0 ||
        fill_statics(klass, statics, static_count) != 0 ||
        fill_own_instance_fields(klass, instances, instance_count) != 0 ||
        link_interfaces(klass, dex) != 0) {
        free_class_members(klass);
        free(klass);
        return NULL;
    }
    if (insert_class(linker, klass) != 0) {
        free_class_members(klass);
        free(klass);
        return NULL;
    }
    return klass;
}

static int define_static_value(ClassLinker *linker, const char *descriptor, const char *name,
                               const char *type, int kind, JValue value)
{
    ArtClass *klass;
    ArtField *field;
    uint32_t i;

    if (linker == NULL || descriptor == NULL || name == NULL || type == NULL) {
        return -1;
    }
    klass = class_linker_find(linker, descriptor);
    if (klass == NULL) {
        klass = create_class(linker, descriptor, "Ljava/lang/Object;", NULL, NULL, 0, NULL, 0, NULL, 0,
                             CLASS_KIND_STUB);
        if (klass == NULL) {
            return -1;
        }
    }
    for (i = 0; i < klass->static_count; i++) {
        field = klass->static_fields[i];
        if (field != NULL && field->name != NULL && strcmp(field->name, name) == 0) {
            if (field->kind != kind) {
                return -1;
            }
            klass->static_values[i] = value;
            return 0;
        }
    }
    field = new_field_node(klass, klass->descriptor, name, type, 0, klass->static_count, kind);
    if (field == NULL) {
        return -1;
    }
    if (append_static_field(klass, field, value, (struct DexEncodedValue){0}) != 0) {
        free(field);
        return -1;
    }
    return 0;
}

int class_linker_define_static_int(ClassLinker *linker, const char *descriptor, const char *name,
                                   int32_t value)
{
    JValue stored;

    memset(&stored, 0, sizeof(stored));
    stored.i = value;
    return define_static_value(linker, descriptor, name, "I", ART_FIELD_INT, stored);
}

int class_linker_define_static_object(ClassLinker *linker, const char *descriptor,
                                      const char *name, const char *type, void *value)
{
    JValue stored;

    memset(&stored, 0, sizeof(stored));
    stored.l = value;
    return define_static_value(linker, descriptor, name, type, ART_FIELD_OBJECT, stored);
}

static int hierarchy_cycle(const ClassLinker *linker)
{
    const ArtClass *klass;

    for (klass = linker->all; klass != NULL; klass = klass->next) {
        const ArtClass *slow = klass;
        const ArtClass *fast = klass->super;

        while (fast != NULL && fast->super != NULL) {
            if (slow == fast) {
                return 1;
            }
            slow = slow->super;
            fast = fast->super->super;
        }
    }
    return 0;
}

static int link_supers(ClassLinker *linker)
{
    int guard;

    for (guard = 0; guard < 64; guard++) {
        ArtClass *klass;
        int progress = 0;

        for (klass = linker->all; klass != NULL; klass = klass->next) {
            ArtClass *parent;
            const char *parent_name;

            if (klass->super != NULL || klass->superclass == NULL) {
                continue;
            }
            parent = class_linker_find(linker, klass->superclass);
            if (parent == NULL) {
                parent_name = (strcmp(klass->superclass, "Ljava/lang/Object;") == 0)
                                  ? NULL
                                  : "Ljava/lang/Object;";
                parent = create_class(linker, klass->superclass, parent_name, NULL, NULL, 0, NULL, 0,
                                      NULL, 0, CLASS_KIND_STUB);
                if (parent == NULL) {
                    return -1;
                }
                progress = 1;
            }
            if (parent != klass) {
                klass->super = parent;
                progress = 1;
            }
        }
        if (!progress) {
            for (klass = linker->all; klass != NULL; klass = klass->next) {
                if (klass->super_unknown) {
                    continue;
                }
                if (klass->superclass != NULL && klass->super == NULL) {
                    return -1;
                }
            }
            if (hierarchy_cycle(linker)) {
                return -1;
            }
            return 0;
        }
    }
    return -1;
}

static void attach_nesting(ArtClass *klass, const struct DexClassNesting *nest)
{
    if (klass == NULL || nest == NULL) {
        return;
    }
    klass->has_inner_class = nest->has_inner_class;
    klass->inner_name = nest->inner_name;
    klass->enclosing_class = nest->enclosing_class;
    klass->has_enclosing_method = nest->has_enclosing_method;
    klass->enclosing_method_class = nest->method_class;
    klass->enclosing_method_name = nest->method_name;
    klass->enclosing_method_proto = nest->method_proto;
}

static int on_dex_class(void *user, const char *descriptor, const char *superclass,
                        const struct DexField *statics, uint32_t static_count,
                        const struct DexField *instances, uint32_t instance_count,
                        const struct DexDeclaredMethod *methods, uint32_t method_count,
                        const struct DexClassNesting *nesting)
{
    struct LoadState *state = user;
    ArtClass *existing = class_linker_find(state->linker, descriptor);

    if (existing != NULL && existing->kind == CLASS_KIND_DEX) {
        return 0;
    }
    if (existing != NULL) {
        uint32_t i;
        char *owned = existing->descriptor_owned ? (char *)existing->descriptor : NULL;

        existing->descriptor = descriptor;
        existing->descriptor_owned = 0;
        for (i = 0; i < existing->static_count; i++) {
            if (existing->static_fields[i] != NULL) {
                existing->static_fields[i]->owner = descriptor;
            }
        }
        for (i = 0; i < existing->own_instance_count; i++) {
            if (existing->own_instance_fields[i] != NULL) {
                existing->own_instance_fields[i]->owner = descriptor;
            }
        }
        free(owned);
        existing->superclass = superclass;
        existing->super = NULL;
        existing->super_unknown = 0;
        if (fill_methods(existing, state->dex, methods, method_count) != 0 ||
            fill_statics(existing, statics, static_count) != 0 ||
            fill_own_instance_fields(existing, instances, instance_count) != 0 ||
            link_interfaces(existing, state->dex) != 0) {
            state->failed = 1;
            return -1;
        }
        existing->kind = CLASS_KIND_DEX;
        attach_nesting(existing, nesting);
        return 0;
    }
    {
        ArtClass *created =
            create_class(state->linker, descriptor, superclass, state->dex, statics, static_count,
                         instances, instance_count, methods, method_count, CLASS_KIND_DEX);
        if (created == NULL) {
            state->failed = 1;
            return -1;
        }
        attach_nesting(created, nesting);
    }
    return 0;
}

static int class_is_live(const ArtClass *all, const ArtClass *klass)
{
    const ArtClass *cursor;

    for (cursor = all; cursor != NULL; cursor = cursor->next) {
        if (cursor == klass) {
            return 1;
        }
    }
    return 0;
}

static void rollback_to(ClassLinker *linker, ArtClass *previous_head)
{
    ArtClass *doomed = NULL;
    ArtClass *kept;
    size_t i;

    while (linker->all != previous_head) {
        ArtClass *klass = linker->all;
        linker->all = klass->next;
        klass->next = doomed;
        doomed = klass;
    }
    for (kept = linker->all; kept != NULL; kept = kept->next) {
        ArtClass *dead;
        for (dead = doomed; dead != NULL; dead = dead->next) {
            if (kept->super == dead) {
                kept->super = NULL;
            }
        }
    }
    while (doomed != NULL) {
        ArtClass *next = doomed->next;

        free_class_members(doomed);
        free(doomed);
        doomed = next;
    }
    for (i = 0; i < CLASS_BUCKETS; i++) {
        struct ClassNode **link = &linker->buckets[i];
        while (*link != NULL) {
            if (!class_is_live(linker->all, (*link)->klass)) {
                struct ClassNode *dead = *link;
                *link = dead->next;
                free(dead);
            } else {
                link = &(*link)->next;
            }
        }
    }
}

int class_linker_add_dex(ClassLinker *linker, DexFile *dex)
{
    struct LoadState state;
    ArtClass *previous_head;

    if (linker == NULL || dex == NULL) {
        return -1;
    }
    previous_head = linker->all;
    state.linker = linker;
    state.dex = dex;
    state.failed = 0;
    if (dex_file_visit_classes(dex, on_dex_class, &state) != 0 || state.failed ||
        link_supers(linker) != 0) {
        rollback_to(linker, previous_head);
        return -1;
    }
    {
        ArtClass *klass;

        for (klass = linker->all; klass != NULL; klass = klass->next) {
            uint32_t i;

            if (klass->interface_count > 0) {
                if (alloc_interface_classes(klass) != 0) {
                    rollback_to(linker, previous_head);
                    return -1;
                }
                for (i = 0; i < klass->interface_count; i++) {
                    klass->interface_classes[i] =
                        class_linker_find(linker, klass->interfaces[i]);
                }
            }
            if (klass->kind == CLASS_KIND_DEX && klass->dex == dex) {
                klass->load_state = CLASS_LOAD_LOADED;
            }
        }
    }
    return 0;
}

static int find_registered_class_def(const ClassLinker *linker, const char *descriptor,
                                     DexFile **out_dex, uint32_t *out_idx)
{
    size_t i;

    if (linker == NULL || linker->runtime == NULL || descriptor == NULL) {
        return -1;
    }
    for (i = 0; i < linker->runtime->dex_count; i++) {
        DexFile *dex = linker->runtime->dexes[i];
        uint32_t class_idx = 0;
        int found;

        found = dex_file_find_class_def(dex, descriptor, &class_idx);
        if (found < 0) {
            return -1;
        }
        if (found == 0) {
            if (out_dex != NULL) {
                *out_dex = dex;
            }
            if (out_idx != NULL) {
                *out_idx = class_idx;
            }
            return 0;
        }
    }
    return 1;
}

static int upgrade_class_from_def(ArtClass *klass, DexFile *dex, const struct DexClassDef *def)
{
    uint32_t i;
    char *owned;

    if (klass == NULL || dex == NULL || def == NULL || def->descriptor == NULL) {
        return -1;
    }
    owned = klass->descriptor_owned ? (char *)klass->descriptor : NULL;
    klass->descriptor = def->descriptor;
    klass->descriptor_owned = 0;
    for (i = 0; i < klass->static_count; i++) {
        if (klass->static_fields[i] != NULL) {
            klass->static_fields[i]->owner = def->descriptor;
        }
    }
    for (i = 0; i < klass->own_instance_count; i++) {
        if (klass->own_instance_fields[i] != NULL) {
            klass->own_instance_fields[i]->owner = def->descriptor;
        }
    }
    free(owned);
    klass->superclass = def->superclass;
    klass->super = NULL;
    klass->super_unknown = 0;
    if (fill_methods(klass, dex, def->methods, def->method_count) != 0 ||
        fill_statics(klass, def->statics, def->static_count) != 0 ||
        fill_own_instance_fields(klass, def->instances, def->instance_count) != 0 ||
        link_interfaces(klass, dex) != 0) {
        return -1;
    }
    klass->kind = CLASS_KIND_DEX;
    attach_nesting(klass, def->nesting);
    return 0;
}

static ArtClass *fail_class_load(ArtClass *klass)
{
    if (klass != NULL) {
        klass->load_state = CLASS_LOAD_ERROR;
    }
    return NULL;
}

/* Keep a failed class in the linker. Callers may already hold the pointer. */
static ArtClass *record_class_load_error(ClassLinker *linker, ArtClass *klass,
                                         const char *descriptor)
{
    char *owned;

    if (klass == NULL && linker != NULL && descriptor != NULL) {
        klass = class_linker_find(linker, descriptor);
    }
    if (klass == NULL && linker != NULL && descriptor != NULL) {
        owned = strdup(descriptor);
        if (owned == NULL) {
            return NULL;
        }
        klass = create_class(linker, owned, NULL, NULL, NULL, 0, NULL, 0, NULL, 0, CLASS_KIND_STUB);
        if (klass == NULL) {
            free(owned);
            return NULL;
        }
        klass->descriptor_owned = 1;
    }
    return fail_class_load(klass);
}

static int load_class_dependencies(ClassLinker *linker, ArtClass *klass)
{
    uint32_t i;
    ArtClass *parent;

    if (linker == NULL || klass == NULL) {
        return -1;
    }
    if (klass->superclass != NULL) {
        parent = class_linker_load_class(linker, klass->superclass);
        if (parent == NULL || parent == klass) {
            return -1;
        }
        klass->super = parent;
    }
    if (alloc_interface_classes(klass) != 0) {
        return -1;
    }
    for (i = 0; i < klass->interface_count; i++) {
        ArtClass *iface;

        if (klass->interfaces[i] == NULL) {
            return -1;
        }
        iface = class_linker_load_class(linker, klass->interfaces[i]);
        if (iface == NULL || iface == klass) {
            return -1;
        }
        klass->interface_classes[i] = iface;
    }
    return 0;
}

ArtClass *class_linker_load_class(ClassLinker *linker, const char *descriptor)
{
    ArtClass *klass;
    DexFile *dex = NULL;
    uint32_t class_idx = 0;
    int found;
    struct DexClassDef def;

    if (linker == NULL || !descriptor_ok(descriptor)) {
        return NULL;
    }
    if (primitive_descriptor(descriptor) || array_descriptor(descriptor)) {
        return class_linker_ensure(linker, descriptor);
    }
    klass = class_linker_find(linker, descriptor);
    if (klass != NULL) {
        if (klass->load_state == CLASS_LOAD_LOADED) {
            return klass;
        }
        /* A load already on the stack is a cycle. A previous failure stays failed. */
        if (klass->load_state == CLASS_LOAD_LOADING || klass->load_state == CLASS_LOAD_ERROR) {
            return NULL;
        }
    }
    if (klass == NULL || klass->kind != CLASS_KIND_DEX || klass->dex == NULL) {
        found = find_registered_class_def(linker, descriptor, &dex, &class_idx);
        if (found > 0) {
            /* Descriptor is absent from every registered DEX. Leave any stub UNLOADED. */
            return NULL;
        }
        if (found < 0) {
            return record_class_load_error(linker, klass, descriptor);
        }
        if (dex_file_read_class_def(dex, class_idx, &def) != 0) {
            return record_class_load_error(linker, klass, descriptor);
        }
        if (klass == NULL) {
            klass = create_class(linker, def.descriptor, def.superclass, dex, def.statics,
                                 def.static_count, def.instances, def.instance_count, def.methods,
                                 def.method_count, CLASS_KIND_DEX);
            if (klass == NULL) {
                dex_file_class_def_free(&def);
                return record_class_load_error(linker, NULL, descriptor);
            }
            attach_nesting(klass, def.nesting);
        } else if (upgrade_class_from_def(klass, dex, &def) != 0) {
            dex_file_class_def_free(&def);
            return fail_class_load(klass);
        }
        dex_file_class_def_free(&def);
    }
    klass->load_state = CLASS_LOAD_LOADING;
    if (load_class_dependencies(linker, klass) != 0) {
        return fail_class_load(klass);
    }
    klass->load_state = CLASS_LOAD_LOADED;
    return klass;
}
