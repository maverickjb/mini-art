#include "runtime_natives.h"

#include <stddef.h>

struct RuntimeNativeBinding {
    const char *class_desc;
    const char *name;
    const char *proto;
    ArtNativeFn fn;
};

int native_register_runtime(Runtime *rt)
{
    static const struct RuntimeNativeBinding rows[] = {
        {"Ljava/lang/Object;", "getClass", "()Ljava/lang/Class;", native_object_get_class},
        {"Ljava/lang/Object;", "internalClone", "()Ljava/lang/Object;", native_object_internal_clone},
        {"Ljava/lang/Object;", "identityHashCodeNative", "(Ljava/lang/Object;)I",
         native_identity_hash_code},
        {"Ljava/lang/String;", "charAt", "(I)C", native_string_char_at},
        {"Ljava/lang/String;", "getCharsNoCheck", "(II[CI)V", native_string_get_chars_no_check},
        {"Ljava/lang/String;", "fastSubstring", "(II)Ljava/lang/String;", native_string_fast_substring},
        {"Ljava/lang/String;", "doReplace", "(CC)Ljava/lang/String;", native_string_do_replace},
        {"Ljava/lang/Class;", "forName", "(Ljava/lang/String;)Ljava/lang/Class;",
         native_class_for_name},
        {"Ljava/lang/Class;", "getField", "(Ljava/lang/String;)Ljava/lang/reflect/Field;",
         native_class_get_field},
        {"Ljava/lang/Class;", "getDeclaredField", "(Ljava/lang/String;)Ljava/lang/reflect/Field;",
         native_class_get_declared_field},
        {"Ljava/lang/reflect/Field;", "get", "(Ljava/lang/Object;)Ljava/lang/Object;",
         native_field_get},
        {"Ljava/lang/Class;", "getMethod",
         "(Ljava/lang/String;[Ljava/lang/Class;)Ljava/lang/reflect/Method;", native_class_get_method},
        {"Ljava/lang/Class;", "getDeclaredMethod",
         "(Ljava/lang/String;[Ljava/lang/Class;)Ljava/lang/reflect/Method;", native_class_get_method},
        {"Ljava/lang/reflect/Method;", "invoke",
         "(Ljava/lang/Object;[Ljava/lang/Object;)Ljava/lang/Object;", native_method_invoke},
        {"Ljava/lang/Class;", "getEnumConstants", "()[Ljava/lang/Object;",
         native_class_get_enum_constants},
        {"Ljava/lang/Class;", "getNameNative", "()Ljava/lang/String;", native_class_get_name},
        {"Ljava/lang/Class;", "isInstance", "(Ljava/lang/Object;)Z", native_class_is_instance},
        {"Ljava/lang/Class;", "isAssignableFrom", "(Ljava/lang/Class;)Z",
         native_class_is_assignable_from},
        {"Ljava/lang/Class;", "getSuperclass", "()Ljava/lang/Class;", native_class_get_superclass},
        {"Ljava/lang/Class;", "isAnonymousClass", "()Z", native_class_is_anonymous},
        {"Ljava/lang/Class;", "getEnclosingClass", "()Ljava/lang/Class;", native_class_get_enclosing},
        {"Ljava/lang/Class;", "getDeclaringClass", "()Ljava/lang/Class;", native_class_get_declaring},
        {"Ljava/lang/Class;", "getInnerClassName", "()Ljava/lang/String;", native_class_inner_name},
        {"Ljava/lang/Class;", "getEnclosingMethodNative", "()Ljava/lang/reflect/Method;",
         native_class_enclosing_member},
        {"Ljava/lang/Class;", "getEnclosingConstructorNative", "()Ljava/lang/reflect/Constructor;",
         native_class_enclosing_member},
        {"Ljava/lang/Double;", "doubleToLongBits", "(D)J", native_double_to_long_bits},
        {"Ljava/lang/Double;", "longBitsToDouble", "(J)D", native_long_bits_to_double},
        {"Ljava/lang/Float;", "floatToIntBits", "(F)I", native_float_to_int_bits},
        {"Ljava/lang/Float;", "intBitsToFloat", "(I)F", native_int_bits_to_float},
        {"Ljava/lang/System;", "arraycopy", "(Ljava/lang/Object;ILjava/lang/Object;II)V",
         native_system_arraycopy},
        {"Ljava/lang/reflect/Array;", "newInstance", "(Ljava/lang/Class;I)Ljava/lang/Object;",
         native_array_new_instance},
        {"Ldalvik/system/VMStack;", "getCallingClassLoader", "()Ljava/lang/ClassLoader;",
         native_vmstack_get_calling_class_loader},
        {"Ljava/lang/ref/WeakReference;", "get", "()Ljava/lang/Object;", native_weak_reference_get},
    };
    size_t i;

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        if (runtime_register_native(rt, rows[i].class_desc, rows[i].name, rows[i].proto,
                                    rows[i].fn) != 0) {
            return -1;
        }
    }
    return 0;
}
