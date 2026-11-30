#include "abi.h"

#include <stdio.h>
#include <string.h>

enum { JNI_VERSION_1_6 = 0x00010006 };

int jni_onload(NativeLib *lib, void *vm)
{
    typedef int (*OnLoadFn)(void *java_vm, void *reserved);
    OnLoadFn onload = NULL;
    void *symbol;
    int version;

    if (lib == NULL || vm == NULL) {
        return -1;
    }
    symbol = native_loader_symbol(lib, "JNI_OnLoad");
    if (symbol == NULL) {
        return -1;
    }
    memcpy(&onload, &symbol, sizeof(onload));
    version = onload(vm, NULL);
    fprintf(stderr, "JNI_OnLoad %#x\n", version);
    return version == JNI_VERSION_1_6 ? 0 : -1;
}
