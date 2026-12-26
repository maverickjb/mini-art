#ifndef MINI_ART_RUNTIME_NATIVES_H
#define MINI_ART_RUNTIME_NATIVES_H

#include "runtime.h"

/* Runtime Native Java primitives. Registration is native_register_runtime(). */
int native_register_runtime(Runtime *rt);

int native_object_get_class(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_object_internal_clone(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_identity_hash_code(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_for_name(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_get_field(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_get_declared_field(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_field_get(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_get_method(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_method_invoke(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_get_enum_constants(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_get_name(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_is_instance(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_is_assignable_from(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_get_superclass(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_is_anonymous(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_get_enclosing(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_get_declaring(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_inner_name(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_class_enclosing_member(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_string_char_at(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_string_get_chars_no_check(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_string_fast_substring(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_string_do_replace(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_double_to_long_bits(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_long_bits_to_double(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_float_to_int_bits(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_int_bits_to_float(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_system_arraycopy(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_array_new_instance(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);
int native_vmstack_get_calling_class_loader(Runtime *rt, const JValue *args, uint32_t argc,
                                            JValue *result);
int native_weak_reference_get(Runtime *rt, const JValue *args, uint32_t argc, JValue *result);

#endif
