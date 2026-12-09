#ifndef MINI_ART_CLASS_LINKER_H
#define MINI_ART_CLASS_LINKER_H

#include "runtime.h"

/* NULL means the parent is not known yet. java.lang.Object also returns NULL
 * because its missing parent is the root. */
const char *class_linker_framework_superclass(const char *descriptor);
int class_linker_visit_interfaces(const ClassLinker *linker, const char *descriptor,
                                  int (*visit)(void *user, const char *iface), void *user);
int class_linker_add_dex(ClassLinker *linker, DexFile *dex);
ArtClass *class_linker_find(const ClassLinker *linker, const char *descriptor);
/* Returns loaded metadata, or creates it for a primitive, an array of a resolved
 * element, java.lang.Object, java.lang.Class, or a known framework class. */
ArtClass *class_linker_ensure(ClassLinker *linker, const char *descriptor);
JavaObject *class_linker_class_object(const ArtClass *klass);
void class_linker_set_class_object(ArtClass *klass, JavaObject *object);
ArtClass *class_linker_super(const ArtClass *klass);
const char *class_linker_descriptor(const ArtClass *klass);
/* InnerClass with a null name. A '$' in the descriptor is not enough. */
int class_linker_is_anonymous(const ArtClass *klass);
/* EnclosingClass annotation, or the class of EnclosingMethod. */
const char *class_linker_enclosing_class(const ArtClass *klass);
/* EnclosingClass when InnerClass names a member. Local and anonymous classes return NULL. */
const char *class_linker_declaring_class(const ArtClass *klass);
const char *class_linker_inner_name(const ArtClass *klass);
ArtMethod *class_linker_find_declared(const ArtClass *klass, const char *name, const char *proto);
ArtField *class_linker_find_static(ArtClass *klass, const char *name);
ArtField *class_linker_find_static_type(ArtClass *klass, const char *type);
/* Fields declared on this class only (linked list). */
ArtField *class_linker_declared_instance_fields(const ArtClass *klass);
ArtField *class_linker_find_declared_instance(const ArtClass *klass, const char *name);
int class_linker_define_static_int(ClassLinker *linker, const char *descriptor, const char *name,
                                   int32_t value);
int class_linker_define_static_object(ClassLinker *linker, const char *descriptor,
                                      const char *name, const char *type, void *value);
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
