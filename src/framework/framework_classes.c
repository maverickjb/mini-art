#include "framework_classes.h"

#include <string.h>

typedef struct FrameworkMetadata {
    int min_sdk;
    int max_sdk;
    const FrameworkClassDef *classes;
    size_t class_count;
} FrameworkMetadata;

static const char *const string_interfaces[] = {
    "Ljava/lang/CharSequence;",
};

static const char *const collection_interfaces[] = {
    "Ljava/lang/Iterable;",
};

static const char *const set_interfaces[] = {
    "Ljava/util/Collection;",
};

static const char *const abstract_collection_interfaces[] = {
    "Ljava/util/Collection;",
};

static const char *const abstract_set_interfaces[] = {
    "Ljava/util/Set;",
};

static const char *const map_interfaces[] = {
    "Ljava/util/Map;",
};

static const char *const list_interfaces[] = {
    "Ljava/util/Collection;",
};

static const char *const abstract_list_interfaces[] = {
    "Ljava/util/List;",
};

static const char *const executor_service_interfaces[] = {
    "Ljava/util/concurrent/Executor;",
};

static const char *const abstract_executor_interfaces[] = {
    "Ljava/util/concurrent/ExecutorService;",
};

/* Relations that hold for the API levels mini-art runs. A later level that
 * changes a superclass or interface gets its own FrameworkMetadata row. */
static const FrameworkClassDef kClasses[] = {
    {"Ljava/lang/Throwable;", "Ljava/lang/Object;", NULL, 0},
    {"Ljava/lang/Exception;", "Ljava/lang/Throwable;", NULL, 0},
    {"Ljava/lang/Error;", "Ljava/lang/Throwable;", NULL, 0},
    {"Ljava/lang/RuntimeException;", "Ljava/lang/Exception;", NULL, 0},
    {"Ljava/lang/NullPointerException;", "Ljava/lang/RuntimeException;", NULL, 0},
    {"Ljava/lang/IllegalMonitorStateException;", "Ljava/lang/RuntimeException;", NULL, 0},
    {"Ljava/lang/String;", "Ljava/lang/Object;", string_interfaces, 1},
    {"Ljava/lang/Iterable;", "Ljava/lang/Object;", NULL, 0},
    {"Ljava/util/Collection;", "Ljava/lang/Object;", collection_interfaces, 1},
    {"Ljava/util/Set;", "Ljava/lang/Object;", set_interfaces, 1},
    {"Ljava/util/AbstractCollection;", "Ljava/lang/Object;", abstract_collection_interfaces, 1},
    {"Ljava/util/AbstractSet;", "Ljava/util/AbstractCollection;", abstract_set_interfaces, 1},
    {"Ljava/util/concurrent/CopyOnWriteArraySet;", "Ljava/util/AbstractSet;", NULL, 0},
    {"Ljava/util/Map;", "Ljava/lang/Object;", NULL, 0},
    {"Ljava/util/AbstractMap;", "Ljava/lang/Object;", map_interfaces, 1},
    {"Ljava/util/HashMap;", "Ljava/util/AbstractMap;", map_interfaces, 1},
    {"Ljava/util/LinkedHashMap;", "Ljava/util/HashMap;", map_interfaces, 1},
    {"Ljava/util/List;", "Ljava/lang/Object;", list_interfaces, 1},
    {"Ljava/util/AbstractList;", "Ljava/util/AbstractCollection;", abstract_list_interfaces, 1},
    {"Ljava/util/ArrayList;", "Ljava/util/AbstractList;", abstract_list_interfaces, 1},
    {"Ljava/util/concurrent/Executor;", "Ljava/lang/Object;", NULL, 0},
    {"Ljava/util/concurrent/ExecutorService;", "Ljava/lang/Object;", executor_service_interfaces, 1},
    {"Ljava/util/concurrent/AbstractExecutorService;", "Ljava/lang/Object;",
     abstract_executor_interfaces, 1},
    {"Ljava/util/concurrent/ThreadPoolExecutor;", "Ljava/util/concurrent/AbstractExecutorService;",
     abstract_executor_interfaces, 1},
    {"Landroid/content/Context;", "Ljava/lang/Object;", NULL, 0},
    {"Landroid/content/ContextWrapper;", "Landroid/content/Context;", NULL, 0},
    {"Landroid/content/ContextThemeWrapper;", "Landroid/content/ContextWrapper;", NULL, 0},
    {"Landroid/app/Activity;", "Landroid/content/ContextThemeWrapper;", NULL, 0},
    {"Landroid/view/View;", "Ljava/lang/Object;", NULL, 0},
    {"Landroid/view/SurfaceView;", "Landroid/view/View;", NULL, 0},
    {"Landroid/view/ViewGroup;", "Landroid/view/View;", NULL, 0},
    {"Landroid/widget/TextView;", "Landroid/view/View;", NULL, 0},
    {"Landroid/widget/Button;", "Landroid/widget/TextView;", NULL, 0},
    {"Landroid/widget/Toast;", "Ljava/lang/Object;", NULL, 0},
    {"Landroid/os/Bundle;", "Ljava/lang/Object;", NULL, 0},
};

static const FrameworkMetadata kMetadata[] = {
    {1, 100, kClasses, sizeof(kClasses) / sizeof(kClasses[0])},
};

static int g_sdk;

void framework_set_sdk(int sdk)
{
    if (sdk > 0) {
        g_sdk = sdk;
    }
}

const FrameworkClassDef *framework_find_class(const char *descriptor)
{
    size_t table;
    size_t i;

    if (descriptor == NULL || g_sdk <= 0) {
        return NULL;
    }
    for (table = 0; table < sizeof(kMetadata) / sizeof(kMetadata[0]); table++) {
        const FrameworkMetadata *metadata = &kMetadata[table];

        if (g_sdk < metadata->min_sdk || g_sdk > metadata->max_sdk) {
            continue;
        }
        for (i = 0; i < metadata->class_count; i++) {
            if (strcmp(metadata->classes[i].descriptor, descriptor) == 0) {
                return &metadata->classes[i];
            }
        }
    }
    return NULL;
}

int framework_visit_interfaces(const char *descriptor, int (*visit)(void *user, const char *iface),
                               void *user)
{
    const FrameworkClassDef *def = framework_find_class(descriptor);
    size_t i;

    if (visit == NULL) {
        return -1;
    }
    if (def == NULL) {
        return 1;
    }
    for (i = 0; i < def->interface_count; i++) {
        if (def->interfaces[i] == NULL || visit(user, def->interfaces[i]) != 0) {
            return def->interfaces[i] == NULL ? -1 : 0;
        }
    }
    return 0;
}
