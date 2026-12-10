#include "framework.h"
#include "java_object.h"

#include <stdio.h>
#include <stdlib.h>

extern unsigned char framework_dex[];
extern unsigned int framework_dex_len;

int android_compat_init(Runtime *rt, const RuntimeConfig *config)
{
    JavaObject *fingerprint;

    if (rt == NULL || config == NULL || config->sdk_version <= 0) {
        return -1;
    }
    /* Load hierarchy from Java before the first String so CharSequence and friends
     * come from framework.dex. */
    if (runtime_load_dex(rt, framework_dex, framework_dex_len) != 0) {
        return -1;
    }
    fingerprint = java_object_new(rt, "Ljava/lang/String;");
    if (fingerprint == NULL) {
        return -1;
    }
    java_string_set_value(rt, fingerprint, "mini-art/mini-art/mini-art:9/mini-art/0:user/release-keys");
    if (runtime_define_static_int(rt, "Landroid/os/Build$VERSION;", "SDK_INT",
                                  config->sdk_version) != 0 ||
        runtime_define_static_object(rt, "Landroid/os/Build;", "FINGERPRINT", "Ljava/lang/String;",
                                     fingerprint) != 0) {
        return -1;
    }
    {
        char *shown = java_string_utf8(fingerprint);

        fprintf(stderr, "Build.FINGERPRINT %s\n", shown != NULL ? shown : "");
        free(shown);
    }
    return 0;
}
