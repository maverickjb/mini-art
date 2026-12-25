#ifndef MINI_ART_RUNTIME_H
#define MINI_ART_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#include "apk.h"
#include "dex.h"

typedef struct Runtime Runtime;
typedef struct JavaObject JavaObject;
typedef struct ClassLinker ClassLinker;
typedef struct ArtClass ArtClass;
typedef struct Heap Heap;
typedef struct ArtThread ArtThread;
typedef struct ArtMethod ArtMethod;

typedef union JValue {
    int32_t i;
    int64_t j;
    uint32_t u;
    float f;
    double d;
    void *l;
} JValue;

typedef int (*ArtNativeFn)(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
typedef int (*ArtClassInitFn)(Runtime *rt, ArtClass *klass);

Runtime *runtime_create(void);
void runtime_destroy(Runtime *rt);
int runtime_define_static_int(Runtime *rt, const char *descriptor, const char *name,
                              int32_t value);
int runtime_define_static_object(Runtime *rt, const char *descriptor, const char *name,
                                 const char *type, void *value);
int runtime_set_native_clinit(Runtime *rt, const char *descriptor, ArtClassInitFn fn);

/* Register an opened DEX. On success the Runtime owns dex and closes it later.
 * Registration does not create, upgrade, or link ArtClass objects.
 * On failure the caller still owns dex. */
int runtime_register_dex(Runtime *rt, DexFile *dex);
size_t runtime_dex_count(const Runtime *rt);
/* Borrowed registered DEX, or NULL when index is out of range. */
DexFile *runtime_dex_at(Runtime *rt, size_t index);
/* Open and register a DEX. Classes are loaded later by ensure/resolve. */
int runtime_load_dex(Runtime *rt, const uint8_t *bytes, size_t size);
int runtime_register_native(Runtime *rt, const char *class_desc, const char *name,
                            const char *proto, ArtNativeFn fn);
void runtime_set_resource_string(Runtime *rt,
                                 const char *(*lookup)(void *cookie, uint32_t res_id),
                                 void *cookie);
void runtime_set_resource_value(Runtime *rt,
                                int (*lookup)(void *cookie, uint32_t res_id, uint8_t *value_type,
                                              uint32_t *data),
                                void *cookie);
void runtime_set_resource_style(Runtime *rt,
                                int (*lookup)(void *cookie, uint32_t style_id, uint32_t *parent,
                                              const ResourceStyleEntry **entries, size_t *count),
                                void *cookie);
const char *runtime_resource_string(const Runtime *rt, uint32_t res_id);
int runtime_resource_value(const Runtime *rt, uint32_t res_id, uint8_t *value_type, uint32_t *data);
int runtime_resource_style(const Runtime *rt, uint32_t style_id, uint32_t *parent,
                           const ResourceStyleEntry **entries, size_t *count);

ArtMethod *runtime_find_method(Runtime *rt, const char *class_desc,
                               const char *name, const char *proto);
ArtMethod *runtime_resolve_method(Runtime *rt, DexFile *dex, uint32_t method_idx);
ArtField *runtime_resolve_field(Runtime *rt, DexFile *dex, uint32_t field_idx);
/* Load the class if needed, then run <clinit>. Returns -1 when the class
 * cannot be loaded or initialization fails. */
int runtime_initialize_class(Runtime *rt, const char *descriptor);
const char *runtime_super_descriptor(Runtime *rt, const char *descriptor);
int runtime_is_assignable(Runtime *rt, const char *object_desc, const char *target);
JavaObject *runtime_class_object(Runtime *rt, const char *descriptor);
/* Class mirror for this ArtClass. Creates Ljava/lang/Class; once. */
JavaObject *runtime_class_object_for(Runtime *rt, ArtClass *klass);
/* Loaded class when a DEX definition exists, otherwise a stub.
 * NULL when the descriptor is invalid or a previous load failed. */
ArtClass *runtime_ensure_class(Runtime *rt, const char *descriptor);
int runtime_get_static(Runtime *rt, DexFile *dex, uint32_t field_idx, int kind, JValue *out);
int runtime_set_static(Runtime *rt, DexFile *dex, uint32_t field_idx, int kind, JValue value);
ArtMethod *runtime_resolve_virtual(Runtime *rt, const char *class_desc, const char *name,
                                   const char *proto);
ArtMethod *runtime_resolve_super(Runtime *rt, const ArtMethod *caller, uint32_t method_idx);
ArtMethod *runtime_resolve_interface(Runtime *rt, const char *class_desc, const char *name,
                                     const char *proto);
int runtime_invoke(Runtime *rt, ArtMethod *method, JValue *args, JValue *result);
/* Allocate the process Application and run its Java constructor and onCreate. */
int runtime_start_application(Runtime *rt);
/* Store that Application in Activity.mApplication. */
int runtime_activity_set_application(Runtime *rt, JavaObject *activity);

int art_method_is_native(const ArtMethod *method);
int art_method_is_abstract(const ArtMethod *method);
ArtClass *art_method_declaring(const ArtMethod *method);
DexFile *art_method_dex(const ArtMethod *method);
uint32_t art_method_id(const ArtMethod *method);
ArtNativeFn art_method_native(const ArtMethod *method);

Heap *heap_create(void);
void heap_destroy(Heap *heap);
/* Allocate and register a managed instance or array. Heap owns the result. */
JavaObject *heap_alloc_object(Heap *heap);
JavaObject *heap_alloc_array(Heap *heap, size_t bytes);
/* Drop a managed allocation that failed after registration. */
void heap_release(Heap *heap, JavaObject *object);
Heap *runtime_heap(Runtime *rt);

/* ArtThread is the runtime record for one OS thread. It is not java.lang.Thread. */
ArtThread *art_thread_attach(Runtime *rt);
int art_thread_detach(Runtime *rt);
ArtThread *art_thread_current(void);
Runtime *art_thread_runtime(const ArtThread *thread);
void art_thread_enter_java(ArtThread *thread);
void art_thread_leave_java(ArtThread *thread);
void art_thread_set_pending_exception(ArtThread *thread, JavaObject *exception);
JavaObject *art_thread_pending_exception(const ArtThread *thread);
/* Reserved GC root walk: visit every attached thread's pending exception. */
void runtime_visit_thread_roots(Runtime *rt, void (*visitor)(JavaObject *object, void *cookie),
                                void *cookie);

/* The exception stays pending across caller frames until move-exception takes it
 * or it leaves runtime_invoke. These helpers use the current ArtThread. */
void runtime_set_pending_exception(Runtime *rt, JavaObject *exception);
JavaObject *runtime_pending_exception(const Runtime *rt);

ClassLinker *class_linker_create(Runtime *rt);
void class_linker_destroy(ClassLinker *linker);

int interpreter_invoke(Runtime *rt, ArtMethod *method, JValue *args, JValue *result);
int jni_call(ArtThread *thread, ArtMethod *method, JValue *args, JValue *result);

int well_known_classes_init(Runtime *rt);
size_t well_known_class_count(void);
const char *well_known_class_descriptor(size_t index);

#endif
