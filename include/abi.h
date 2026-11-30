#ifndef MINI_ART_ABI_H
#define MINI_ART_ABI_H

#include <stddef.h>

typedef struct NativeLib NativeLib;

NativeLib *native_loader_load(const char *path);
/* Maps an ELF image and applies relative relocations. Does not dlopen it. */
NativeLib *native_loader_map(const void *bytes, size_t size);
void native_loader_close(NativeLib *lib);
void *native_loader_symbol(NativeLib *lib, const char *name);

/* Calls JNI_OnLoad. vm is the Runtime that receives RegisterNatives. */
int jni_onload(NativeLib *lib, void *vm);

#endif
