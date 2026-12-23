#ifndef MINI_ART_JAVA_OBJECT_H
#define MINI_ART_JAVA_OBJECT_H

#include "runtime.h"

#include <stdint.h>

typedef struct JavaObject JavaObject;

JavaObject *java_object_new(Runtime *rt, const char *class_desc);
JavaObject *java_object_new_array(Runtime *rt, const char *class_desc, int32_t length);
int java_object_array_data(const JavaObject *object, int32_t *length, int *width, void **data);
int java_object_check(const void *value);
ArtClass *java_object_klass(const JavaObject *object);
const char *java_object_class(const JavaObject *object);
/* UTF-16 char[] stored as value, with String's count and hash. */
void java_string_set_value(Runtime *rt, JavaObject *object, const char *text);
/* Malloc'd UTF-8 of String.value. NULL when that array is missing. Caller frees. */
char *java_string_utf8(const JavaObject *string);
/* One UTF-8 sequence. Returns its byte length, 0 at the terminator, or -1. */
int java_utf8_decode(const unsigned char *text, uint32_t *code);
/* Stable non-zero identity hash. 0 when object is not a JavaObject. */
uint32_t java_object_identity_hash_code(JavaObject *object);
/* owner is the declaring class descriptor. NULL matches the name alone. */
int java_object_set_field(JavaObject *object, const char *owner, const char *name, JValue value);
int java_object_get_field(const JavaObject *object, const char *owner, const char *name, JValue *out);
/* 1 when an iput has stored this field. A missing field still reads as zero. */
int java_object_has_field(const JavaObject *object, const char *owner, const char *name);
/* Resolved ArtField slot access (iget/iput). */
int java_object_set_art_field(JavaObject *object, ArtField *field, JValue value);
int java_object_get_art_field(const JavaObject *object, ArtField *field, JValue *out);
/* Shallow copy of an array or instance. NULL when the source is not a Java object. */
JavaObject *java_object_clone(Runtime *rt, JavaObject *object);
void java_object_set_represented_class(JavaObject *object, ArtClass *klass);
ArtClass *java_object_represented_class(const JavaObject *object);
/* 0: acquired. -1: the monitor could not be created. 1: this thread does not own it. */
int java_object_monitor_enter(JavaObject *object, int (*suspend)(void), void (*resume)(int saved));
int java_object_monitor_exit(JavaObject *object);
/* Free one heap-owned object or array, including fields and its monitor. */
void java_managed_destroy(JavaObject *object, int is_array);
size_t java_managed_object_size(void);

#endif
