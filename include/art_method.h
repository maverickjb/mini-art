#ifndef MINI_ART_ART_METHOD_H
#define MINI_ART_ART_METHOD_H

#include "runtime.h"

/* Declaration / source of the method. This is independent of whether a C
 * implementation is currently bound in native_fn. */
typedef enum {
    METHOD_KIND_DEX = 0,     /* Java/DEX method; may have a code_item */
    METHOD_KIND_NATIVE = 1,  /* DEX declared ACC_NATIVE */
    METHOD_KIND_ABSTRACT = 2,/* DEX declared ACC_ABSTRACT, no body */
    METHOD_KIND_RUNTIME = 3  /* Host method with no DEX declaration */
} ArtMethodKind;

/* Independently allocated. The declaring class owns the node; caches and frames
 * may retain the pointer for the class lifetime. names_owned is set when name
 * and proto were copied for a host native that has no DEX declaration.
 *
 * kind records the declaration. native_fn records a bound C implementation.
 * ACC_NATIVE / ACC_ABSTRACT stay in access_flags as DEX metadata. */
struct ArtMethod {
    ArtClass *declaring;
    ArtMethodKind kind;
    DexFile *dex;
    uint32_t method_idx;
    uint32_t access_flags;
    uint32_t code_off;
    const char *name;
    const char *proto;
    int names_owned;
    ArtNativeFn native_fn;
};

#endif
