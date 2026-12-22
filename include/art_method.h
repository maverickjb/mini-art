#ifndef MINI_ART_ART_METHOD_H
#define MINI_ART_ART_METHOD_H

#include "runtime.h"

/* Independently allocated. The declaring class owns the node; caches and frames
 * may retain the pointer for the class lifetime. names_owned is set when name
 * and proto were copied for a host native that has no DEX declaration. */
struct ArtMethod {
    ArtClass *declaring;
    DexFile *dex;
    uint32_t method_idx;
    uint32_t access_flags;
    uint32_t code_off;
    const char *name;
    const char *proto;
    int is_native;
    int names_owned;
    ArtNativeFn fn;
};

#endif
