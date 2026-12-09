#ifndef MINI_ART_ART_FIELD_H
#define MINI_ART_ART_FIELD_H

#include <stdint.h>

typedef struct ArtClass ArtClass;

enum {
    ART_FIELD_INT = 0,
    ART_FIELD_WIDE = 1,
    ART_FIELD_OBJECT = 2
};

/* Field metadata. Static values live in declaring->static_values[slot].
 * Instance values still live on the object (FieldSlot list for now). kind is the
 * value shape (INT/WIDE/OBJECT), not static-vs-instance. */
struct ArtField {
    ArtClass *declaring;
    const char *name;
    const char *type;
    uint32_t access_flags;
    uint32_t slot;
    int kind;
    struct ArtField *next;
};

#endif
