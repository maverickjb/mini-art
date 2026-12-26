#ifndef MINI_ART_CLASS_LINKER_H
#define MINI_ART_CLASS_LINKER_H

#include "runtime.h"

/* Class definition load state. Separate from init_state, which tracks <clinit>.
 * UNLOADED: stub or DEX class whose definition is not installed yet.
 * LOADING: load of this class is in progress.
 * LOADED: definition is installed and required supers/interfaces are resolved.
 * ERROR: load of this class failed.
 * Primitive and array classes start LOADED and skip ordinary DEX loading. */
typedef enum ClassLoadState {
    CLASS_LOAD_UNLOADED = 0,
    CLASS_LOAD_LOADING = 1,
    CLASS_LOAD_LOADED = 2,
    CLASS_LOAD_ERROR = 3
} ClassLoadState;

ArtClass *class_linker_find(const ClassLinker *linker, const char *descriptor);
ClassLoadState class_linker_load_state(const ArtClass *klass);
/* Load one class from the Runtime's registered DEX files. Recursively loads
 * the superclass and direct interfaces, then marks LOADED. Field, parameter,
 * and return types are not loaded. Returns a LOADED class, or NULL.
 * Missing descriptor: no ArtClass is created. Found but failed: the ArtClass
 * stays in the linker as CLASS_LOAD_ERROR. A previous ERROR fails immediately.
 * A missing super or interface definition is stubbed so incomplete DEX files
 * can still link. Primitive and array classes keep their special handling. */
ArtClass *class_linker_load_class(ClassLinker *linker, const char *descriptor);
/* Load the class when a registered DEX defines it. Otherwise return a stub.
 * Primitive and array classes keep their special handling. A previous
 * CLASS_LOAD_ERROR or an in-progress LOADING class returns NULL. */
ArtClass *class_linker_ensure(ClassLinker *linker, const char *descriptor);
JavaObject *class_linker_class_object(const ArtClass *klass);
void class_linker_set_class_object(ArtClass *klass, JavaObject *object);
ArtClass *class_linker_super(const ArtClass *klass);
const char *class_linker_descriptor(const ArtClass *klass);
/* Defining DEX, or NULL for stubs, arrays, and primitives. The class borrows it. */
DexFile *class_linker_defining_dex(const ArtClass *klass);
uint32_t class_linker_interface_count(const ArtClass *klass);
/* Direct interface descriptor borrowed from the defining DEX. */
const char *class_linker_interface_at(const ArtClass *klass, uint32_t index);
/* Loaded direct interface, or NULL when that interface is not resolved yet. */
ArtClass *class_linker_interface_class_at(const ArtClass *klass, uint32_t index);
/* InnerClass with a null name. A '$' in the descriptor is not enough. */
int class_linker_is_anonymous(const ArtClass *klass);
int class_linker_has_inner_class(const ArtClass *klass);
/* EnclosingClass annotation, or the class of EnclosingMethod. */
const char *class_linker_enclosing_class(const ArtClass *klass);
/* EnclosingClass when InnerClass names a member. Local and anonymous classes return NULL. */
const char *class_linker_declaring_class(const ArtClass *klass);
const char *class_linker_inner_name(const ArtClass *klass);
int class_linker_has_enclosing_method(const ArtClass *klass);
const char *class_linker_enclosing_method_class(const ArtClass *klass);
const char *class_linker_enclosing_method_name(const ArtClass *klass);
const char *class_linker_enclosing_method_proto(const ArtClass *klass);
ArtMethod *class_linker_find_declared(const ArtClass *klass, const char *name, const char *proto);
uint32_t class_linker_method_count(const ArtClass *klass);
ArtMethod *class_linker_method_at(const ArtClass *klass, uint32_t index);
/* Bind fn onto the class's canonical method, creating a host node if needed.
 * A DEX body or an abstract declaration is left unchanged. Binding does not
 * rewrite the method's declaration kind. */
ArtMethod *class_linker_bind_native(ClassLinker *linker, const char *descriptor, const char *name,
                                    const char *proto, ArtNativeFn fn);
/* Install or refresh the DEX declaration on klass. The node keeps its address. */
ArtMethod *class_linker_install_dex_method(ArtClass *klass, DexFile *dex, uint32_t method_idx,
                                           uint32_t access_flags, uint32_t code_off);
ArtField *class_linker_find_static(ArtClass *klass, const char *name);
ArtField *class_linker_find_static_type(ArtClass *klass, const char *type);
/* Flattened instance layout size (builds it on first use). */
uint32_t class_linker_instance_field_count(ArtClass *klass);
/* Lookup in the flattened layout. owner NULL matches by name only. */
ArtField *class_linker_find_instance(ArtClass *klass, const char *owner, const char *name);
/* Append a synthetic instance field onto klass's flattened layout. */
ArtField *class_linker_define_instance(ArtClass *klass, const char *owner, const char *name,
                                       const char *type, int kind);
int class_linker_define_static_int(ClassLinker *linker, const char *descriptor, const char *name,
                                   int32_t value);
int class_linker_define_static_object(ClassLinker *linker, const char *descriptor,
                                      const char *name, const char *type, void *value);
/* Non-NULL only when field lives in declaring->static_fields. */
JValue *class_linker_static_value(ArtField *field);
/* 0: not started. 1: initializing or initialized. -1: initialization failed. */
int class_linker_init_status(const ArtClass *klass);
/* 0: caller must run <clinit>. 1: already initialized, or this thread is
 * initializing it. -1: initialization already failed. */
int class_linker_begin_init(ArtClass *klass);
void class_linker_finish_init(ArtClass *klass, int ok);
int class_linker_set_native_clinit(ClassLinker *linker, const char *descriptor, ArtClassInitFn fn);
ArtClassInitFn class_linker_native_clinit(const ArtClass *klass);

#endif
