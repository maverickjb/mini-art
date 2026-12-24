#include "runtime.h"
#include "runtime_internal.h"

#include "art_field.h"
#include "art_method.h"
#include "class_linker.h"
#include "java_object.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void runtime_flush_method_caches(Runtime *rt);

static const char *super_of(const Runtime *rt, const char *desc)
{
    ArtClass *klass = class_linker_find(rt->linker, desc);
    ArtClass *super = class_linker_super(klass);

    if (super != NULL) {
        return class_linker_descriptor(super);
    }
    if (klass != NULL || desc == NULL || strcmp(desc, "Ljava/lang/Object;") == 0) {
        return NULL;
    }
    /* Stub / unloaded reference types default to Object until DEX links them. */
    if (desc[0] == 'L' || desc[0] == '[') {
        return "Ljava/lang/Object;";
    }
    return NULL;
}

static ArtNativeFn find_native(const Runtime *rt, const char *class_desc, const char *name,
                               const char *proto)
{
    struct NativeEntry *entry;

    for (entry = rt->natives; entry != NULL; entry = entry->next) {
        if (strcmp(entry->class_desc, class_desc) == 0 && strcmp(entry->name, name) == 0 &&
            strcmp(entry->proto, proto) == 0) {
            return entry->fn;
        }
    }
    return NULL;
}

static ArtMethod *find_code_method(Runtime *rt, const char *class_desc, const char *name,
                                   const char *proto)
{
    ArtClass *klass = class_linker_find(rt->linker, class_desc);
    ArtMethod *declared;
    size_t i;

    /* A declaration with no DEX body is native or abstract. The registered
     * native is bound later. Keep walking for a real body. */
    if (klass == NULL) {
        klass = class_linker_ensure(rt->linker, class_desc);
    }
    declared = class_linker_find_declared(klass, name, proto);
    if (declared != NULL && declared->kind == METHOD_KIND_DEX && declared->code_off != 0) {
        return declared;
    }
    if (klass != NULL && declared != NULL) {
        return NULL;
    }
    for (i = 0; i < rt->dex_count; i++) {
        uint32_t method_idx;
        const CodeItem *code;

        if (dex_file_find_method(rt->dexes[i], class_desc, name, proto, &method_idx) != 0) {
            continue;
        }
        code = dex_file_code_item(rt->dexes[i], method_idx);
        if (klass == NULL) {
            return NULL;
        }
        declared = class_linker_install_dex_method(klass, rt->dexes[i], method_idx, 0,
                                                   code != NULL ? 1u : 0u);
        /* Installing a declaration can change subclass and interface dispatch. */
        runtime_flush_method_caches(rt);
        if (declared != NULL && declared->kind == METHOD_KIND_DEX && declared->code_off != 0) {
            return declared;
        }
        return NULL;
    }
    return NULL;
}

Runtime *runtime_create(void)
{
    Runtime *rt = calloc(1, sizeof(*rt));
    if (rt == NULL) {
        return NULL;
    }

    rt->heap = heap_create();
    if (pthread_mutex_init(&rt->threads_lock, NULL) != 0) {
        runtime_destroy(rt);
        return NULL;
    }
    rt->threads_lock_ready = 1;
    rt->linker = class_linker_create(rt);
    if (rt->heap == NULL || art_thread_attach(rt) == NULL || rt->linker == NULL ||
        well_known_classes_init(rt) != 0) {
        runtime_destroy(rt);
        return NULL;
    }

    return rt;
}

int runtime_define_static_int(Runtime *rt, const char *descriptor, const char *name, int32_t value)
{
    if (rt == NULL) {
        return -1;
    }
    return class_linker_define_static_int(rt->linker, descriptor, name, value);
}

int runtime_define_static_object(Runtime *rt, const char *descriptor, const char *name,
                                 const char *type, void *value)
{
    if (rt == NULL) {
        return -1;
    }
    return class_linker_define_static_object(rt->linker, descriptor, name, type, value);
}

int runtime_set_native_clinit(Runtime *rt, const char *descriptor, ArtClassInitFn fn)
{
    if (rt == NULL) {
        return -1;
    }
    return class_linker_set_native_clinit(rt->linker, descriptor, fn);
}

static void resolve_cache_flush(struct ResolveCache *cache)
{
    size_t i;

    if (cache == NULL) {
        return;
    }
    for (i = 0; i < RESOLVE_CACHE_BUCKETS; i++) {
        struct ResolveCacheEntry *entry = cache->buckets[i];

        while (entry != NULL) {
            struct ResolveCacheEntry *next = entry->next;

            free(entry->name);
            free(entry->proto);
            free(entry);
            entry = next;
        }
        cache->buckets[i] = NULL;
    }
}

static void runtime_flush_method_caches(Runtime *rt)
{
    if (rt == NULL) {
        return;
    }
    resolve_cache_flush(&rt->virtual_cache);
    resolve_cache_flush(&rt->interface_cache);
}

void runtime_destroy(Runtime *rt)
{
    size_t i;

    if (rt == NULL) {
        return;
    }
    while (rt->natives != NULL) {
        struct NativeEntry *next = rt->natives->next;
        free(rt->natives->class_desc);
        free(rt->natives->name);
        free(rt->natives->proto);
        free(rt->natives);
        rt->natives = next;
    }
    /* Stop Java threads before destroying monitors and managed objects. */
    runtime_detach_all_threads(rt);
    if (rt->threads_lock_ready) {
        pthread_mutex_destroy(&rt->threads_lock);
        rt->threads_lock_ready = 0;
    }
    heap_destroy(rt->heap);
    rt->heap = NULL;
    /* Caches borrow ArtClass and ArtMethod pointers from the linker. */
    runtime_flush_method_caches(rt);
    class_linker_destroy(rt->linker);
    rt->linker = NULL;
    for (i = 0; i < rt->dex_count; i++) {
        dex_file_close(rt->dexes[i]);
    }
    free(rt->dexes);
    free(rt);
}

int runtime_register_dex(Runtime *rt, DexFile *dex)
{
    DexFile **grown;
    size_t i;

    if (rt == NULL || dex == NULL) {
        return -1;
    }
    for (i = 0; i < rt->dex_count; i++) {
        if (rt->dexes[i] == dex) {
            return -1;
        }
    }
    grown = realloc(rt->dexes, (rt->dex_count + 1) * sizeof(*grown));
    if (grown == NULL) {
        return -1;
    }
    rt->dexes = grown;
    rt->dexes[rt->dex_count++] = dex;
    return 0;
}

size_t runtime_dex_count(const Runtime *rt)
{
    return rt != NULL ? rt->dex_count : 0;
}

DexFile *runtime_dex_at(Runtime *rt, size_t index)
{
    if (rt == NULL || index >= rt->dex_count) {
        return NULL;
    }
    return rt->dexes[index];
}

static void runtime_drop_last_dex(Runtime *rt)
{
    DexFile *dex;

    if (rt == NULL || rt->dex_count == 0) {
        return;
    }
    rt->dex_count--;
    dex = rt->dexes[rt->dex_count];
    rt->dexes[rt->dex_count] = NULL;
    dex_file_close(dex);
}

int runtime_load_dex(Runtime *rt, const uint8_t *bytes, size_t size)
{
    DexFile *dex;

    if (rt == NULL) {
        return -1;
    }
    dex = dex_file_open(bytes, size);
    if (dex == NULL) {
        return -1;
    }
    if (runtime_register_dex(rt, dex) != 0) {
        dex_file_close(dex);
        return -1;
    }
    if (class_linker_add_dex(rt->linker, dex) != 0) {
        runtime_drop_last_dex(rt);
        return -1;
    }
    /* Stub upgrades and newly linked methods can change earlier resolutions. */
    runtime_flush_method_caches(rt);
    return 0;
}

int runtime_register_native(Runtime *rt, const char *class_desc, const char *name,
                            const char *proto, ArtNativeFn fn)
{
    struct NativeEntry *entry;

    if (rt == NULL || class_desc == NULL || name == NULL || proto == NULL || fn == NULL) {
        return -1;
    }
    entry = calloc(1, sizeof(*entry));
    if (entry == NULL) {
        return -1;
    }
    entry->class_desc = strdup(class_desc);
    entry->name = strdup(name);
    entry->proto = strdup(proto);
    entry->fn = fn;
    if (entry->class_desc == NULL || entry->name == NULL || entry->proto == NULL) {
        free(entry->class_desc);
        free(entry->name);
        free(entry->proto);
        free(entry);
        return -1;
    }
    entry->next = rt->natives;
    rt->natives = entry;
    /* A newly registered native can replace a previously inherited target. */
    runtime_flush_method_caches(rt);
    return 0;
}

void runtime_set_resource_string(Runtime *rt, const char *(*lookup)(void *cookie, uint32_t res_id),
                                 void *cookie)
{
    if (rt == NULL) {
        return;
    }
    rt->res_string = lookup;
    rt->res_cookie = cookie;
}

void runtime_set_resource_value(Runtime *rt,
                                int (*lookup)(void *cookie, uint32_t res_id, uint8_t *value_type,
                                              uint32_t *data),
                                void *cookie)
{
    if (rt == NULL) {
        return;
    }
    rt->res_value = lookup;
    if (cookie != NULL) {
        rt->res_cookie = cookie;
    }
}

void runtime_set_resource_style(Runtime *rt,
                                int (*lookup)(void *cookie, uint32_t style_id, uint32_t *parent,
                                              const ResourceStyleEntry **entries, size_t *count),
                                void *cookie)
{
    if (rt == NULL) {
        return;
    }
    rt->res_style = lookup;
    if (cookie != NULL) {
        rt->res_cookie = cookie;
    }
}

Heap *runtime_heap(Runtime *rt)
{
    if (rt == NULL) {
        return NULL;
    }
    return rt->heap;
}

const char *runtime_resource_string(const Runtime *rt, uint32_t res_id)
{
    if (rt == NULL || rt->res_string == NULL) {
        return NULL;
    }
    return rt->res_string(rt->res_cookie, res_id);
}

int runtime_resource_value(const Runtime *rt, uint32_t res_id, uint8_t *value_type, uint32_t *data)
{
    if (rt == NULL || rt->res_value == NULL) {
        return -1;
    }
    return rt->res_value(rt->res_cookie, res_id, value_type, data);
}

int runtime_resource_style(const Runtime *rt, uint32_t style_id, uint32_t *parent,
                           const ResourceStyleEntry **entries, size_t *count)
{
    if (rt == NULL || rt->res_style == NULL) {
        return -1;
    }
    return rt->res_style(rt->res_cookie, style_id, parent, entries, count);
}

ArtMethod *runtime_find_method(Runtime *rt, const char *class_desc, const char *name,
                               const char *proto)
{
    if (rt == NULL) {
        return NULL;
    }
    return find_code_method(rt, class_desc, name, proto);
}

static ArtMethod *bind_native_method(Runtime *rt, const char *class_desc, const char *name,
                                     const char *proto, ArtNativeFn fn)
{
    return class_linker_bind_native(rt->linker, class_desc, name, proto, fn);
}

static int is_constructor_name(const char *name)
{
    return name != NULL && (strcmp(name, "<init>") == 0 || strcmp(name, "<clinit>") == 0);
}

static ArtMethod *find_interface_default(Runtime *rt, const char *class_desc, const char *name,
                                         const char *proto, int depth);

/* Look for a default method on iface, then on the interfaces it extends.
 * A missing descriptor is not a match. */
static ArtMethod *default_on_interface(Runtime *rt, const char *iface, const char *name,
                                       const char *proto, int depth)
{
    ArtMethod *method;

    if (rt == NULL || iface == NULL || name == NULL || proto == NULL || depth > 32) {
        return NULL;
    }
    /* Default methods live on the interface. Abstract declarations have no code. */
    runtime_ensure_class(rt, iface);
    method = find_code_method(rt, iface, name, proto);
    if (method != NULL) {
        return method;
    }
    return find_interface_default(rt, iface, name, proto, depth + 1);
}

/*
 * invoke-interface can land on a class that only implements the older overload.
 * The missing signature is then the interface default method.
 */
static ArtMethod *find_interface_default(Runtime *rt, const char *class_desc, const char *name,
                                         const char *proto, int depth)
{
    const char *cursor;

    if (rt == NULL || class_desc == NULL || name == NULL || proto == NULL || depth > 32) {
        return NULL;
    }
    for (cursor = class_desc; cursor != NULL; cursor = super_of(rt, cursor)) {
        ArtClass *klass;
        uint32_t i;
        uint32_t count;

        klass = runtime_ensure_class(rt, cursor);
        count = class_linker_interface_count(klass);
        for (i = 0; i < count; i++) {
            const char *iface = class_linker_interface_at(klass, i);
            ArtMethod *method;

            if (iface == NULL) {
                continue;
            }
            method = default_on_interface(rt, iface, name, proto, depth);
            if (method != NULL) {
                return method;
            }
        }
        if (depth > 0) {
            /* Parent interfaces are walked by default_on_interface; do not climb Object. */
            break;
        }
    }
    return NULL;
}

/*
 * DEX body wins over a C binding on the same class. Natives stand in only when
 * that class has no code_item (framework host services, or a true ACC_NATIVE).
 * Constructors stay on the declaring class — never fall through to Object.<init>.
 */
static ArtMethod *resolve_on_class(Runtime *rt, const char *class_desc, const char *name,
                                   const char *proto)
{
    const char *cursor;
    int depth;
    int constructors = is_constructor_name(name);

    for (cursor = class_desc, depth = 0; cursor != NULL && depth < 32; depth++) {
        ArtMethod *method = find_code_method(rt, cursor, name, proto);
        ArtNativeFn fn;

        if (method != NULL) {
            return method;
        }
        fn = find_native(rt, cursor, name, proto);
        if (fn != NULL) {
            return bind_native_method(rt, cursor, name, proto, fn);
        }
        if (constructors) {
            return NULL;
        }
        cursor = super_of(rt, cursor);
    }
    if (!constructors) {
        return find_interface_default(rt, class_desc, name, proto, 0);
    }
    return NULL;
}

static unsigned resolve_hash(const ArtClass *receiver, const char *name, const char *proto)
{
    unsigned hash = (unsigned)((uintptr_t)receiver >> 4);

    while (*name != '\0') {
        hash = hash * 33u + (unsigned char)*name++;
    }
    while (*proto != '\0') {
        hash = hash * 33u + (unsigned char)*proto++;
    }
    return hash;
}

static ArtMethod *resolve_cache_lookup(const struct ResolveCache *cache, ArtClass *receiver,
                                       const char *name, const char *proto)
{
    struct ResolveCacheEntry *entry;

    if (cache == NULL || receiver == NULL || name == NULL || proto == NULL) {
        return NULL;
    }
    for (entry = cache->buckets[resolve_hash(receiver, name, proto) % RESOLVE_CACHE_BUCKETS];
         entry != NULL; entry = entry->next) {
        if (entry->receiver == receiver && strcmp(entry->name, name) == 0 &&
            strcmp(entry->proto, proto) == 0) {
            return entry->method;
        }
    }
    return NULL;
}

static void resolve_cache_store(struct ResolveCache *cache, ArtClass *receiver, const char *name,
                                const char *proto, ArtMethod *method)
{
    struct ResolveCacheEntry *entry;
    unsigned bucket;

    if (cache == NULL || receiver == NULL || name == NULL || proto == NULL || method == NULL) {
        return;
    }
    if (resolve_cache_lookup(cache, receiver, name, proto) != NULL) {
        return;
    }
    entry = calloc(1, sizeof(*entry));
    if (entry == NULL) {
        return;
    }
    entry->name = strdup(name);
    entry->proto = strdup(proto);
    if (entry->name == NULL || entry->proto == NULL) {
        free(entry->name);
        free(entry->proto);
        free(entry);
        return;
    }
    entry->receiver = receiver;
    entry->method = method;
    bucket = resolve_hash(receiver, name, proto) % RESOLVE_CACHE_BUCKETS;
    entry->next = cache->buckets[bucket];
    cache->buckets[bucket] = entry;
}

/* Cache key is the receiver class plus the requested signature. The current
 * virtual and interface entry points resolve by that pair, so the same method
 * reference from two DEX files shares one result. Failed lookups are not stored. */
static ArtMethod *resolve_cached(Runtime *rt, struct ResolveCache *cache, const char *class_desc,
                                 const char *name, const char *proto)
{
    ArtClass *receiver;
    ArtMethod *method;

    receiver = runtime_ensure_class(rt, class_desc);
    method = resolve_cache_lookup(cache, receiver, name, proto);
    if (method != NULL) {
        return method;
    }
    method = resolve_on_class(rt, class_desc, name, proto);
    if (method == NULL) {
        fprintf(stderr, "unresolved %s->%s%s\n", class_desc, name, proto);
        return NULL;
    }
    resolve_cache_store(cache, receiver, name, proto, method);
    return method;
}

ArtMethod *runtime_resolve_virtual(Runtime *rt, const char *class_desc, const char *name,
                                   const char *proto)
{
    if (rt == NULL || class_desc == NULL || name == NULL || proto == NULL) {
        return NULL;
    }
    return resolve_cached(rt, &rt->virtual_cache, class_desc, name, proto);
}

ArtMethod *runtime_resolve_interface(Runtime *rt, const char *class_desc, const char *name,
                                     const char *proto)
{
    if (rt == NULL || class_desc == NULL || name == NULL || proto == NULL) {
        return NULL;
    }
    return resolve_cached(rt, &rt->interface_cache, class_desc, name, proto);
}

ArtMethod *runtime_resolve_super(Runtime *rt, const ArtMethod *caller, uint32_t method_idx)
{
    const char *caller_class = NULL;
    const char *ref_class = NULL;
    const char *name = NULL;
    const char *proto = NULL;
    const char *super;
    ArtMethod *method;
    DexFile *dex;

    if (rt == NULL || caller == NULL) {
        return NULL;
    }
    dex = art_method_dex(caller);
    caller_class = class_linker_descriptor(art_method_declaring(caller));
    if (caller_class == NULL &&
        dex_file_method_at(dex, art_method_id(caller), &caller_class, NULL, NULL) != 0) {
        return NULL;
    }
    if (dex_file_method_at(dex, method_idx, &ref_class, &name, &proto) != 0) {
        return NULL;
    }
    super = super_of(rt, caller_class);

    if (super == NULL) {
        return NULL;
    }

    method = resolve_on_class(rt, super, name, proto);
    if (method == NULL) {
        fprintf(stderr,
                "unresolved super: caller=%s ref=%s->%s%s\n",
                caller_class, ref_class, name, proto);
    }
    return method;
}

ArtMethod *runtime_resolve_method(Runtime *rt, DexFile *dex, uint32_t method_idx)
{
    const char *class_desc;
    const char *name;
    const char *proto;
    ArtMethod **slot;
    ArtMethod *method;

    if (rt == NULL || dex == NULL) {
        return NULL;
    }
    slot = dex_file_resolved_method(dex, method_idx);
    if (slot == NULL) {
        return NULL;
    }
    if (*slot != NULL) {
        return *slot;
    }
    if (dex_file_method_at(dex, method_idx, &class_desc, &name, &proto) != 0) {
        return NULL;
    }

    method = resolve_on_class(rt, class_desc, name, proto);
    if (method == NULL) {
        fprintf(stderr, "unresolved %s->%s%s\n", class_desc, name, proto);
        return NULL;
    }
    *slot = method;
    return method;
}

ArtField *runtime_resolve_field(Runtime *rt, DexFile *dex, uint32_t field_idx)
{
    const char *class_desc = NULL;
    const char *name = NULL;
    ArtField **resolved;
    ArtField *field;
    ArtClass *klass;
    ArtClass *c;

    if (rt == NULL || dex == NULL) {
        return NULL;
    }
    resolved = dex_file_resolved_field(dex, field_idx);
    if (resolved == NULL) {
        return NULL;
    }
    if (*resolved != NULL) {
        return *resolved;
    }
    if (dex_file_field_at(dex, field_idx, &class_desc, &name, NULL) != 0) {
        return NULL;
    }
    klass = class_linker_find(rt->linker, class_desc);
    if (klass == NULL) {
        fprintf(stderr, "unresolved field %s->%s\n", class_desc, name);
        return NULL;
    }
    for (c = klass; c != NULL; c = class_linker_super(c)) {
        field = class_linker_find_static(c, name);
        if (field != NULL) {
            *resolved = field;
            return field;
        }
    }
    /* Prefer the DEX owner, then any inherited instance field of the same name.
     * Some APKs compile against stubs that name a subclass as the field class. */
    field = class_linker_find_instance(klass, class_desc, name);
    if (field == NULL) {
        field = class_linker_find_instance(klass, NULL, name);
    }
    if (field != NULL) {
        *resolved = field;
        return field;
    }
    fprintf(stderr, "unresolved field %s->%s\n", class_desc, name);
    return NULL;
}

static int ensure_initialized(Runtime *rt, ArtClass *klass)
{
    ArtClass *super;
    ArtMethod *clinit;
    int begin;
    int status;

    if (klass == NULL) {
        return -1;
    }
    status = class_linker_init_status(klass);
    if (status != 0) {
        return status < 0 ? -1 : 0;
    }
    super = class_linker_super(klass);
    if (super != NULL && ensure_initialized(rt, super) != 0) {
        return -1;
    }
    begin = class_linker_begin_init(klass);
    if (begin != 0) {
        return begin < 0 ? -1 : 0;
    }
    if (class_linker_native_clinit(klass) != NULL) {
        if (class_linker_native_clinit(klass)(rt, klass) != 0) {
            fprintf(stderr, "failed to initialize %s\n", class_linker_descriptor(klass));
            class_linker_finish_init(klass, 0);
            return -1;
        }
    } else {
        clinit = class_linker_find_declared(klass, "<clinit>", "()V");
        if (clinit != NULL && clinit->kind == METHOD_KIND_DEX && clinit->code_off != 0) {
            if (interpreter_invoke(rt, clinit, NULL, NULL) != 0) {
                fprintf(stderr, "failed to initialize %s\n", class_linker_descriptor(klass));
                class_linker_finish_init(klass, 0);
                return -1;
            }
        }
    }
    class_linker_finish_init(klass, 1);
    return 0;
}

const char *runtime_super_descriptor(Runtime *rt, const char *descriptor)
{
    if (rt == NULL || descriptor == NULL) {
        return NULL;
    }
    return super_of(rt, descriptor);
}

/* A class is assignable to a type it equals, to an interface it implements, or to a type its superclass reaches. */
static int assignable_from(Runtime *rt, const char *object_desc, const char *target, int depth)
{
    ArtClass *klass;
    uint32_t i;
    uint32_t count;

    if (object_desc == NULL || depth > 32) {
        return 0;
    }
    if (strcmp(object_desc, target) == 0) {
        return 1;
    }
    /* A reference array is assignable when its element type is. Primitive arrays only match themselves. */
    if (object_desc[0] == '[' && target[0] == '[') {
        if (object_desc[1] != 'L' && object_desc[1] != '[') {
            return 0;
        }
        return assignable_from(rt, object_desc + 1, target + 1, depth + 1);
    }
    klass = runtime_ensure_class(rt, object_desc);
    count = class_linker_interface_count(klass);
    for (i = 0; i < count; i++) {
        if (assignable_from(rt, class_linker_interface_at(klass, i), target, depth + 1)) {
            return 1;
        }
    }
    return assignable_from(rt, super_of(rt, object_desc), target, depth + 1);
}

int runtime_is_assignable(Runtime *rt, const char *object_desc, const char *target)
{
    if (rt == NULL || object_desc == NULL || target == NULL) {
        return 0;
    }
    if (strcmp(target, "Ljava/lang/Object;") == 0) {
        return 1;
    }
    /* Every array type implements Cloneable, including primitive arrays. */
    if (object_desc[0] == '[' && strcmp(target, "Ljava/lang/Cloneable;") == 0) {
        return 1;
    }
    return assignable_from(rt, object_desc, target, 0);
}

ArtClass *runtime_ensure_class(Runtime *rt, const char *descriptor)
{
    if (rt == NULL || descriptor == NULL) {
        return NULL;
    }
    return class_linker_ensure(rt->linker, descriptor);
}

JavaObject *runtime_class_object_for(Runtime *rt, ArtClass *klass)
{
    JavaObject *object;

    if (rt == NULL || klass == NULL) {
        return NULL;
    }
    object = class_linker_class_object(klass);
    if (object != NULL) {
        return object;
    }
    object = java_object_new(rt, "Ljava/lang/Class;");
    if (object == NULL) {
        return NULL;
    }
    java_object_set_represented_class(object, klass);
    class_linker_set_class_object(klass, object);
    {
        const char *desc = class_linker_descriptor(klass);
        if (desc != NULL && desc[0] == '[') {
            JavaObject *component = runtime_class_object(rt, desc + 1);
            JValue stored;

            memset(&stored, 0, sizeof(stored));
            stored.l = component;
            java_object_set_field(object, "Ljava/lang/Class;", "componentType", stored);
        }
    }
    return object;
}

JavaObject *runtime_class_object(Runtime *rt, const char *descriptor)
{
    return runtime_class_object_for(rt, runtime_ensure_class(rt, descriptor));
}

int runtime_initialize_class(Runtime *rt, const char *descriptor)
{
    ArtClass *klass;

    if (rt == NULL || descriptor == NULL) {
        return -1;
    }
    klass = class_linker_find(rt->linker, descriptor);
    if (klass == NULL) {
        return 0;
    }
    return ensure_initialized(rt, klass);
}

static int static_access(Runtime *rt, DexFile *dex, uint32_t field_idx, int kind, JValue *value,
                         int store)
{
    ArtField *field = runtime_resolve_field(rt, dex, field_idx);
    JValue *slot;

    if (field == NULL || field->kind != kind) {
        return -1;
    }
    if (ensure_initialized(rt, field->declaring) != 0) {
        return -1;
    }
    slot = class_linker_static_value(field);
    if (slot == NULL) {
        return -1;
    }
    if (store) {
        *slot = *value;
    } else {
        *value = *slot;
    }
    return 0;
}

int runtime_get_static(Runtime *rt, DexFile *dex, uint32_t field_idx, int kind, JValue *out)
{
    JValue value;

    if (out == NULL) {
        return -1;
    }
    memset(&value, 0, sizeof(value));
    if (static_access(rt, dex, field_idx, kind, &value, 0) != 0) {
        return -1;
    }
    *out = value;
    return 0;
}

int runtime_set_static(Runtime *rt, DexFile *dex, uint32_t field_idx, int kind, JValue value)
{
    return static_access(rt, dex, field_idx, kind, &value, 1);
}

static ArtThread *current_thread_for(Runtime *rt)
{
    ArtThread *self = art_thread_current();

    if (rt == NULL) {
        return NULL;
    }
    if (self == NULL) {
        return art_thread_attach(rt);
    }
    if (art_thread_runtime(self) != rt) {
        return NULL;
    }
    return self;
}

void runtime_set_pending_exception(Runtime *rt, JavaObject *exception)
{
    art_thread_set_pending_exception(current_thread_for(rt), exception);
}

JavaObject *runtime_pending_exception(const Runtime *rt)
{
    ArtThread *self = art_thread_current();

    if (rt == NULL || self == NULL || art_thread_runtime(self) != rt) {
        return NULL;
    }
    return art_thread_pending_exception(self);
}

static int invoke_application(Runtime *rt, JavaObject *application, const char *name, const char *proto)
{
    ArtMethod *method;
    JValue arg;

    method = runtime_find_method(rt, "Landroid/app/Application;", name, proto);
    if (method == NULL) {
        fprintf(stderr, "unresolved Landroid/app/Application;->%s%s\n", name, proto);
        return -1;
    }
    memset(&arg, 0, sizeof(arg));
    arg.l = application;
    return runtime_invoke(rt, method, &arg, NULL);
}

int runtime_start_application(Runtime *rt)
{
    JavaObject *application;

    if (rt == NULL) {
        return -1;
    }
    if (rt->application != NULL) {
        return 0;
    }
    application = java_object_new(rt, "Landroid/app/Application;");
    if (application == NULL || invoke_application(rt, application, "<init>", "()V") != 0 ||
        invoke_application(rt, application, "onCreate", "()V") != 0) {
        return -1;
    }
    rt->application = application;
    fprintf(stderr, "Application %p\n", (void *)application);
    return 0;
}

int runtime_activity_set_application(Runtime *rt, JavaObject *activity)
{
    JValue stored;

    if (rt == NULL || rt->application == NULL || !java_object_check(activity)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = rt->application;
    return java_object_set_field(activity, NULL, "mApplication", stored);
}

int runtime_invoke(Runtime *rt, ArtMethod *method, JValue *args, JValue *result)
{
    int rc;
    JavaObject *exception;
    ArtThread *self;

    if (rt == NULL || method == NULL) {
        return -1;
    }
    self = current_thread_for(rt);
    if (self == NULL) {
        return -1;
    }
    rc = interpreter_invoke(rt, method, args, result);
    exception = art_thread_pending_exception(self);
    if (rc != 0 && exception != NULL) {
        fprintf(stderr, "uncaught %s\n", java_object_class(exception));
        art_thread_set_pending_exception(self, NULL);
    }
    return rc;
}

int art_method_is_abstract(const ArtMethod *method)
{
    return method != NULL && method->kind == METHOD_KIND_ABSTRACT;
}

ArtClass *art_method_declaring(const ArtMethod *method)
{
    if (method == NULL) {
        return NULL;
    }
    return method->declaring;
}

int art_method_is_native(const ArtMethod *method)
{
    if (method == NULL || method->code_off != 0 || method->kind == METHOD_KIND_ABSTRACT) {
        return 0;
    }
    /* Invoke as C when a body-less method has a binding, a native declaration,
     * or a host origin. An unbound ACC_NATIVE method is still native. */
    return method->native_fn != NULL || method->kind == METHOD_KIND_NATIVE ||
           method->kind == METHOD_KIND_RUNTIME;
}

DexFile *art_method_dex(const ArtMethod *method)
{
    if (method == NULL) {
        return NULL;
    }
    return method->dex;
}

uint32_t art_method_id(const ArtMethod *method)
{
    if (method == NULL) {
        return 0;
    }
    return method->method_idx;
}

ArtNativeFn art_method_native(const ArtMethod *method)
{
    if (method == NULL) {
        return NULL;
    }
    return method->native_fn;
}
