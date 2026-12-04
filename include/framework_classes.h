#ifndef MINI_ART_FRAMEWORK_CLASSES_H
#define MINI_ART_FRAMEWORK_CLASSES_H

#include <stddef.h>

/* Fixed framework and Java library relations. Which of these a run loads
 * depends on the APK; the relations themselves depend on the API level. */
typedef struct FrameworkClassDef {
    const char *descriptor;
    const char *super_class;
    const char *const *interfaces;
    size_t interface_count;
} FrameworkClassDef;

/* Selects the metadata row whose API range contains sdk. */
void framework_set_sdk(int sdk);
const FrameworkClassDef *framework_find_class(const char *descriptor);
/* 0: the descriptor is a known framework class and its interfaces were
 * visited. 1: it is not in the selected metadata. -1: the visit failed. */
int framework_visit_interfaces(const char *descriptor, int (*visit)(void *user, const char *iface),
                               void *user);

#endif
