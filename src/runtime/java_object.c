#include "java_object.h"

#include "art_field.h"
#include "class_linker.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define JAVA_OBJECT_MAGIC 0x4a4f424au

struct ObjectMonitor {
    pthread_mutex_t mu;
    pthread_cond_t cond;
    pthread_t owner;
    int owned;
    uint32_t count;
};

struct JavaObject {
    uint32_t magic;
    ArtClass *klass;
    JValue *field_values;
    uint8_t *field_set;
    ArtClass *represented_class;
    struct ObjectMonitor *monitor;
    /* Identity hash lives here, not in shadow$_monitor_. Monitors use ObjectMonitor. */
    _Atomic uint32_t identity_hash_code;
};

struct JavaArray {
    struct JavaObject header;
    int32_t length;
    int32_t align_pad;
    uint8_t elements[];
};

_Static_assert(offsetof(struct JavaArray, elements) % 8 == 0,
               "array elements must be 8-byte aligned");

JavaObject *java_object_new(Runtime *rt, const char *class_desc)
{
    JavaObject *object;
    ArtClass *klass;
    uint32_t count;

    klass = runtime_ensure_class(rt, class_desc);
    if (klass == NULL) {
        return NULL;
    }
    object = heap_alloc_object(runtime_heap(rt));
    if (object == NULL) {
        return NULL;
    }
    object->magic = JAVA_OBJECT_MAGIC;
    object->klass = klass;
    count = class_linker_instance_field_count(klass);
    if (count > 0) {
        object->field_values = calloc(count, sizeof(*object->field_values));
        object->field_set = calloc(count, sizeof(*object->field_set));
        if (object->field_values == NULL || object->field_set == NULL) {
            heap_release(runtime_heap(rt), object);
            return NULL;
        }
    }

    return object;
}

static int array_width(const char *desc)
{
    if (desc == NULL || desc[0] != '[') {
        return 0;
    }
    switch (desc[1]) {
    case 'B':
    case 'Z':
        return 1;
    case 'S':
    case 'C':
        return 2;
    case 'I':
    case 'F':
        return 4;
    case 'J':
    case 'D':
        return 8;
    default:
        return (int)sizeof(void *);
    }
}

JavaObject *java_object_new_array(Runtime *rt, const char *class_desc, int32_t length)
{
    struct JavaArray *array;
    ArtClass *klass;
    int width;
    size_t bytes;

    if (length < 0 || length > 1 << 20) {
        return NULL;
    }
    width = array_width(class_desc);
    if (width == 0) {
        return NULL;
    }
    klass = runtime_ensure_class(rt, class_desc);
    if (klass == NULL) {
        return NULL;
    }
    bytes = offsetof(struct JavaArray, elements) + (size_t)length * (size_t)width;
    array = (struct JavaArray *)heap_alloc_array(runtime_heap(rt), bytes);
    if (array == NULL) {
        return NULL;
    }
    array->header.magic = JAVA_OBJECT_MAGIC;
    array->header.klass = klass;
    array->length = length;
    return &array->header;
}

JavaObject *java_object_clone(Runtime *rt, JavaObject *object)
{
    const char *desc;
    int32_t length;
    int width;
    void *src = NULL;
    void *dst = NULL;
    JavaObject *copy;
    uint32_t count;

    if (rt == NULL || !java_object_check(object)) {
        return NULL;
    }
    desc = java_object_class(object);
    if (desc != NULL && desc[0] == '[') {
        if (java_object_array_data(object, &length, &width, &src) != 0) {
            return NULL;
        }
        copy = java_object_new_array(rt, desc, length);
        if (copy == NULL || java_object_array_data(copy, NULL, NULL, &dst) != 0) {
            return NULL;
        }
        if (length > 0 && width > 0) {
            memcpy(dst, src, (size_t)length * (size_t)width);
        }
        return copy;
    }
    copy = java_object_new(rt, desc);
    if (copy == NULL) {
        return NULL;
    }
    count = class_linker_instance_field_count(object->klass);
    if (count > 0 && object->field_values != NULL && copy->field_values != NULL) {
        memcpy(copy->field_values, object->field_values, (size_t)count * sizeof(*copy->field_values));
        if (object->field_set != NULL && copy->field_set != NULL) {
            memcpy(copy->field_set, object->field_set, (size_t)count * sizeof(*copy->field_set));
        }
    }
    java_object_set_represented_class(copy, java_object_represented_class(object));
    return copy;
}

int java_object_array_data(const JavaObject *object, int32_t *length, int *width, void **data)
{
    const struct JavaArray *array;
    int element_width;

    if (!java_object_check(object)) {
        return -1;
    }
    element_width = array_width(class_linker_descriptor(object->klass));
    if (element_width == 0) {
        return -1;
    }
    array = (const struct JavaArray *)object;
    if (length != NULL) {
        *length = array->length;
    }
    if (width != NULL) {
        *width = element_width;
    }
    if (data != NULL) {
        *data = (void *)array->elements;
    }
    return 0;
}

int java_object_check(const void *value)
{
    const JavaObject *object = value;
    return object != NULL && object->magic == JAVA_OBJECT_MAGIC;
}

ArtClass *java_object_klass(const JavaObject *object)
{
    if (!java_object_check(object)) {
        return NULL;
    }
    return object->klass;
}

const char *java_object_class(const JavaObject *object)
{
    return class_linker_descriptor(java_object_klass(object));
}

int java_utf8_decode(const unsigned char *text, uint32_t *code)
{
    unsigned char lead;

    if (text == NULL || code == NULL) {
        return -1;
    }
    lead = text[0];
    if (lead == 0) {
        return 0;
    }
    if (lead < 0x80) {
        *code = lead;
        return 1;
    }
    if ((lead & 0xe0) == 0xc0) {
        if (lead < 0xc2 || (text[1] & 0xc0) != 0x80) {
            return -1;
        }
        *code = ((uint32_t)(lead & 0x1f) << 6) | (text[1] & 0x3f);
        return 2;
    }
    if ((lead & 0xf0) == 0xe0) {
        if ((text[1] & 0xc0) != 0x80 || (text[2] & 0xc0) != 0x80) {
            return -1;
        }
        *code = ((uint32_t)(lead & 0x0f) << 12) | ((uint32_t)(text[1] & 0x3f) << 6) | (text[2] & 0x3f);
        /* Overlong encodings and UTF-8 encoded surrogates are not code points. */
        if (*code < 0x800 || (*code >= 0xd800 && *code <= 0xdfff)) {
            return -1;
        }
        return 3;
    }
    if ((lead & 0xf8) == 0xf0) {
        if ((text[1] & 0xc0) != 0x80 || (text[2] & 0xc0) != 0x80 || (text[3] & 0xc0) != 0x80) {
            return -1;
        }
        *code = ((uint32_t)(lead & 0x07) << 18) | ((uint32_t)(text[1] & 0x3f) << 12) |
                ((uint32_t)(text[2] & 0x3f) << 6) | (text[3] & 0x3f);
        if (*code < 0x10000 || *code > 0x10ffff) {
            return -1;
        }
        return 4;
    }
    return -1;
}

static int utf16_length(const char *text)
{
    const unsigned char *cursor = (const unsigned char *)text;
    int count = 0;

    while (*cursor != 0) {
        uint32_t code;
        int size = java_utf8_decode(cursor, &code);

        if (size <= 0) {
            return -1;
        }
        cursor += size;
        count += code > 0xffffu ? 2 : 1;
    }
    return count;
}

static int store_utf16(uint16_t *units, const unsigned char *text)
{
    while (*text != 0) {
        uint32_t code;
        int size = java_utf8_decode(text, &code);

        if (size <= 0) {
            return -1;
        }
        text += size;
        if (code <= 0xffffu) {
            *units++ = (uint16_t)code;
            continue;
        }
        code -= 0x10000u;
        *units++ = (uint16_t)(0xd800u + (code >> 10));
        *units++ = (uint16_t)(0xdc00u + (code & 0x3ffu));
    }
    return 0;
}

/* Stores UTF-16 units in String.value (declared for mini-art in framework.dex). */
void java_string_set_value(Runtime *rt, JavaObject *object, const char *text)
{
    int units;
    JavaObject *chars;
    int32_t length;
    int width;
    void *data;
    JValue stored;

    if (!java_object_check(object)) {
        return;
    }
    if (text == NULL) {
        text = "";
    }
    units = utf16_length(text);
    if (units < 0) {
        return;
    }
    chars = java_object_new_array(rt, "[C", units);
    if (chars == NULL || (units > 0 && (java_object_array_data(chars, &length, &width, &data) != 0 ||
                                        data == NULL || width != 2 || length != units))) {
        return;
    }
    if (units > 0 && store_utf16(data, (const unsigned char *)text) != 0) {
        return;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = chars;
    /* String uses owner Ljava/lang/String;; StringBuilder keeps value on its own class. */
    if (java_object_set_field(object, "Ljava/lang/String;", "value", stored) != 0 &&
        java_object_set_field(object, NULL, "value", stored) != 0) {
        return;
    }
    /* Android 9 length() is count >>> 1. Bit 0 means the units are not compressed. */
    memset(&stored, 0, sizeof(stored));
    if (units > 0) {
        stored.i = (units << 1) | 1;
    }
    if (java_object_set_field(object, "Ljava/lang/String;", "count", stored) != 0) {
        stored.i = units;
        java_object_set_field(object, NULL, "count", stored);
    }
    stored.i = 0;
    if (java_object_set_field(object, "Ljava/lang/String;", "hash", stored) != 0) {
        java_object_set_field(object, NULL, "hash", stored);
    }
}

static int utf8_encode_unit(uint32_t code, char *out)
{
    if (code < 0x80u) {
        out[0] = (char)code;
        return 1;
    }
    if (code < 0x800u) {
        out[0] = (char)(0xc0u | (code >> 6));
        out[1] = (char)(0x80u | (code & 0x3fu));
        return 2;
    }
    if (code < 0x10000u) {
        out[0] = (char)(0xe0u | (code >> 12));
        out[1] = (char)(0x80u | ((code >> 6) & 0x3fu));
        out[2] = (char)(0x80u | (code & 0x3fu));
        return 3;
    }
    out[0] = (char)(0xf0u | (code >> 18));
    out[1] = (char)(0x80u | ((code >> 12) & 0x3fu));
    out[2] = (char)(0x80u | ((code >> 6) & 0x3fu));
    out[3] = (char)(0x80u | (code & 0x3fu));
    return 4;
}

char *java_string_utf8(const JavaObject *string)
{
    JValue stored;
    int32_t count;
    int width;
    void *data;
    const uint16_t *units;
    char *utf8;
    size_t used;
    int32_t i;

    if (!java_object_check(string)) {
        return NULL;
    }
    /* get_field returns 0 for a missing field with a zeroed value, so a failed
     * String-owner lookup must not skip the AbstractStringBuilder fallback. */
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(string, "Ljava/lang/String;", "value", &stored) != 0 ||
        !java_object_check(stored.l)) {
        memset(&stored, 0, sizeof(stored));
        if (java_object_get_field(string, NULL, "value", &stored) != 0 ||
            !java_object_check(stored.l)) {
            return NULL;
        }
    }
    if (strcmp(java_object_class(stored.l), "[C") != 0 ||
        java_object_array_data(stored.l, &count, &width, &data) != 0 || width != 2 || count < 0 ||
        (count > 0 && data == NULL)) {
        return NULL;
    }
    utf8 = malloc((size_t)count * 3 + 1);
    if (utf8 == NULL) {
        return NULL;
    }
    units = data;
    used = 0;
    for (i = 0; i < count;) {
        uint32_t code = units[i++];

        if (code >= 0xd800u && code <= 0xdbffu && i < count) {
            uint32_t low = units[i];

            if (low >= 0xdc00u && low <= 0xdfffu) {
                i++;
                code = 0x10000u + ((code - 0xd800u) << 10) + (low - 0xdc00u);
            }
        }
        used += (size_t)utf8_encode_unit(code, utf8 + used);
    }
    utf8[used] = '\0';
    return utf8;
}

uint32_t java_object_identity_hash_code(JavaObject *object)
{
    static _Atomic uint32_t next_hash = 1;
    uint32_t hash;

    if (!java_object_check(object)) {
        return 0;
    }
    hash = atomic_load_explicit(&object->identity_hash_code, memory_order_acquire);
    while (hash == 0) {
        uint32_t fresh = atomic_fetch_add_explicit(&next_hash, 1, memory_order_relaxed);

        if (fresh == 0) {
            continue;
        }
        if (atomic_compare_exchange_strong_explicit(&object->identity_hash_code, &hash, fresh,
                                                    memory_order_acq_rel, memory_order_acquire)) {
            return fresh;
        }
    }
    return hash;
}

int java_object_set_art_field(JavaObject *object, ArtField *field, JValue value)
{
    if (!java_object_check(object) || field == NULL || object->field_values == NULL ||
        object->field_set == NULL || field->slot >= class_linker_instance_field_count(object->klass)) {
        return -1;
    }
    object->field_values[field->slot] = value;
    object->field_set[field->slot] = 1;
    return 0;
}

int java_object_get_art_field(const JavaObject *object, ArtField *field, JValue *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
    }
    if (!java_object_check(object) || field == NULL) {
        return -1;
    }
    if (object->field_values == NULL ||
        field->slot >= class_linker_instance_field_count(object->klass)) {
        return 0;
    }
    if (out != NULL) {
        *out = object->field_values[field->slot];
    }
    return 0;
}

int java_object_set_field(JavaObject *object, const char *owner, const char *name, JValue value)
{
    ArtField *field;

    if (!java_object_check(object) || name == NULL) {
        return -1;
    }
    field = class_linker_find_instance(object->klass, owner, name);
    if (field == NULL) {
        return -1;
    }
    return java_object_set_art_field(object, field, value);
}

int java_object_get_field(const JavaObject *object, const char *owner, const char *name, JValue *out)
{
    ArtField *field;

    if (out != NULL) {
        memset(out, 0, sizeof(*out));
    }
    if (!java_object_check(object) || name == NULL) {
        return -1;
    }
    field = class_linker_find_instance(object->klass, owner, name);
    if (field == NULL) {
        return 0;
    }
    return java_object_get_art_field(object, field, out);
}

int java_object_has_field(const JavaObject *object, const char *owner, const char *name)
{
    ArtField *field;

    if (!java_object_check(object) || name == NULL) {
        return 0;
    }
    field = class_linker_find_instance(object->klass, owner, name);
    if (field == NULL || object->field_set == NULL ||
        field->slot >= class_linker_instance_field_count(object->klass)) {
        return 0;
    }
    return object->field_set[field->slot] != 0;
}

void java_object_set_represented_class(JavaObject *object, ArtClass *klass)
{
    if (java_object_check(object)) {
        object->represented_class = klass;
    }
}

ArtClass *java_object_represented_class(const JavaObject *object)
{
    if (!java_object_check(object)) {
        return NULL;
    }
    return object->represented_class;
}

static pthread_mutex_t monitor_install_mu = PTHREAD_MUTEX_INITIALIZER;

/* Created on the first enter. The condition is for threads waiting to enter, not for Object.wait. */
static struct ObjectMonitor *monitor_get(JavaObject *object)
{
    struct ObjectMonitor *monitor;

    pthread_mutex_lock(&monitor_install_mu);
    monitor = object->monitor;
    if (monitor == NULL) {
        int ready = 0;

        monitor = calloc(1, sizeof(*monitor));
        if (monitor != NULL && pthread_mutex_init(&monitor->mu, NULL) == 0) {
            if (pthread_cond_init(&monitor->cond, NULL) == 0) {
                ready = 1;
            } else {
                pthread_mutex_destroy(&monitor->mu);
            }
        }
        if (!ready) {
            free(monitor);
            monitor = NULL;
        } else {
            object->monitor = monitor;
        }
    }
    pthread_mutex_unlock(&monitor_install_mu);
    return monitor;
}

int java_object_monitor_enter(JavaObject *object, int (*suspend)(void), void (*resume)(int saved))
{
    struct ObjectMonitor *monitor;
    pthread_t self;

    if (!java_object_check(object)) {
        return -1;
    }
    monitor = monitor_get(object);
    if (monitor == NULL) {
        return -1;
    }
    self = pthread_self();
    pthread_mutex_lock(&monitor->mu);
    while (monitor->owned && !pthread_equal(monitor->owner, self)) {
        int saved = suspend != NULL ? suspend() : 0;

        pthread_cond_wait(&monitor->cond, &monitor->mu);
        pthread_mutex_unlock(&monitor->mu);
        if (resume != NULL) {
            resume(saved);
        }
        pthread_mutex_lock(&monitor->mu);
    }
    if (monitor->count == UINT32_MAX) {
        pthread_mutex_unlock(&monitor->mu);
        return -1;
    }
    monitor->owned = 1;
    monitor->owner = self;
    monitor->count++;
    pthread_mutex_unlock(&monitor->mu);
    return 0;
}

int java_object_monitor_exit(JavaObject *object)
{
    struct ObjectMonitor *monitor;
    pthread_t self;

    if (!java_object_check(object)) {
        return -1;
    }
    monitor = object->monitor;
    if (monitor == NULL) {
        return 1;
    }
    self = pthread_self();
    pthread_mutex_lock(&monitor->mu);
    if (!monitor->owned || !pthread_equal(monitor->owner, self)) {
        pthread_mutex_unlock(&monitor->mu);
        return 1;
    }
    monitor->count--;
    if (monitor->count == 0) {
        monitor->owned = 0;
        pthread_cond_signal(&monitor->cond);
    }
    pthread_mutex_unlock(&monitor->mu);
    return 0;
}

static void monitor_destroy(struct ObjectMonitor *monitor)
{
    if (monitor == NULL) {
        return;
    }
    pthread_cond_destroy(&monitor->cond);
    pthread_mutex_destroy(&monitor->mu);
    free(monitor);
}

size_t java_managed_object_size(void)
{
    return sizeof(JavaObject);
}

void java_managed_destroy(JavaObject *object, int is_array)
{
    if (object == NULL) {
        return;
    }
    monitor_destroy(object->monitor);
    object->monitor = NULL;
    if (!is_array) {
        free(object->field_values);
        free(object->field_set);
        object->field_values = NULL;
        object->field_set = NULL;
    }
    object->magic = 0;
    free(object);
}
