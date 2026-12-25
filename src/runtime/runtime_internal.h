#ifndef MINI_ART_RUNTIME_INTERNAL_H
#define MINI_ART_RUNTIME_INTERNAL_H

#include "runtime.h"

#include <pthread.h>

struct NativeEntry {
    char *class_desc;
    char *name;
    char *proto;
    ArtNativeFn fn;
    struct NativeEntry *next;
};

enum { RESOLVE_CACHE_BUCKETS = 256 };

/* Successful virtual or interface resolution for one receiver class and signature.
 * name and proto are owned copies. method is borrowed from its declaring class. */
struct ResolveCacheEntry {
    ArtClass *receiver;
    char *name;
    char *proto;
    ArtMethod *method;
    struct ResolveCacheEntry *next;
};

struct ResolveCache {
    struct ResolveCacheEntry *buckets[RESOLVE_CACHE_BUCKETS];
};

struct Runtime {
    ClassLinker *linker;
    Heap *heap;
    ArtThread *threads;
    pthread_mutex_t threads_lock;
    int threads_lock_ready;
    DexFile **dexes;
    size_t dex_count;
    struct NativeEntry *natives;
    struct ResolveCache virtual_cache;
    struct ResolveCache interface_cache;
    const char *(*res_string)(void *cookie, uint32_t res_id);
    int (*res_value)(void *cookie, uint32_t res_id, uint8_t *value_type, uint32_t *data);
    int (*res_style)(void *cookie, uint32_t style_id, uint32_t *parent,
                     const ResourceStyleEntry **entries, size_t *count);
    void *res_cookie;
    JavaObject *application;
};

/* Detach the current thread and free every remaining ArtThread record. */
void runtime_detach_all_threads(Runtime *rt);

#endif
