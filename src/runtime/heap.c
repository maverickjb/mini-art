#include "runtime.h"
#include "java_object.h"

#include <pthread.h>
#include <stdlib.h>

struct ManagedAlloc {
    JavaObject *object;
    int is_array;
    struct ManagedAlloc *next;
};

struct Heap {
    struct ManagedAlloc *managed;
    pthread_mutex_t lock;
    int lock_ready;
};

Heap *heap_create(void)
{
    Heap *heap = calloc(1, sizeof(*heap));

    if (heap == NULL) {
        return NULL;
    }
    if (pthread_mutex_init(&heap->lock, NULL) != 0) {
        free(heap);
        return NULL;
    }
    heap->lock_ready = 1;
    return heap;
}

static int heap_register(Heap *heap, JavaObject *object, int is_array)
{
    struct ManagedAlloc *node;

    if (heap == NULL || object == NULL || !heap->lock_ready) {
        return -1;
    }
    node = calloc(1, sizeof(*node));
    if (node == NULL) {
        return -1;
    }
    node->object = object;
    node->is_array = is_array;
    pthread_mutex_lock(&heap->lock);
    node->next = heap->managed;
    heap->managed = node;
    pthread_mutex_unlock(&heap->lock);
    return 0;
}

JavaObject *heap_alloc_object(Heap *heap)
{
    JavaObject *object;

    if (heap == NULL) {
        return NULL;
    }
    object = calloc(1, java_managed_object_size());
    if (object == NULL) {
        return NULL;
    }
    if (heap_register(heap, object, 0) != 0) {
        free(object);
        return NULL;
    }
    return object;
}

JavaObject *heap_alloc_array(Heap *heap, size_t bytes)
{
    JavaObject *array;

    if (heap == NULL || bytes == 0) {
        return NULL;
    }
    array = calloc(1, bytes);
    if (array == NULL) {
        return NULL;
    }
    if (heap_register(heap, array, 1) != 0) {
        free(array);
        return NULL;
    }
    return array;
}

void heap_release(Heap *heap, JavaObject *object)
{
    struct ManagedAlloc **cursor;
    struct ManagedAlloc *node = NULL;
    int is_array = 0;

    if (heap == NULL || object == NULL || !heap->lock_ready) {
        return;
    }
    pthread_mutex_lock(&heap->lock);
    cursor = &heap->managed;
    while (*cursor != NULL) {
        if ((*cursor)->object == object) {
            node = *cursor;
            *cursor = node->next;
            is_array = node->is_array;
            break;
        }
        cursor = &(*cursor)->next;
    }
    pthread_mutex_unlock(&heap->lock);
    if (node == NULL) {
        return;
    }
    free(node);
    java_managed_destroy(object, is_array);
}

void heap_destroy(Heap *heap)
{
    struct ManagedAlloc *managed;

    if (heap == NULL) {
        return;
    }
    managed = heap->managed;
    heap->managed = NULL;
    while (managed != NULL) {
        struct ManagedAlloc *next = managed->next;

        java_managed_destroy(managed->object, managed->is_array);
        free(managed);
        managed = next;
    }
    if (heap->lock_ready) {
        pthread_mutex_destroy(&heap->lock);
        heap->lock_ready = 0;
    }
    free(heap);
}
