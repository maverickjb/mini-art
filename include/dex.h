#ifndef MINI_ART_DEX_H
#define MINI_ART_DEX_H

#include "art_field.h"

#include <stddef.h>
#include <stdint.h>

typedef struct Apk Apk;
typedef struct DexFile DexFile;
typedef struct CodeItem CodeItem;
typedef struct ArtMethod ArtMethod;
typedef struct ArtField ArtField;

DexFile *dex_file_open(const uint8_t *bytes, size_t size);
void dex_file_close(DexFile *dex);

size_t dex_file_class_count(const DexFile *dex);
const char *dex_file_class_descriptor(const DexFile *dex, uint32_t class_idx);
/* Finds the class definition for descriptor. class_idx is the class_def index.
 * Returns 0 when found, 1 when the descriptor is absent, and -1 for invalid
 * arguments or malformed class-def data. Does not allocate or modify the DEX. */
int dex_file_find_class_def(const DexFile *dex, const char *descriptor, uint32_t *class_idx);

const CodeItem *dex_file_code_item(const DexFile *dex, uint32_t method_idx);
/* Visits the catch handlers whose try covers pc. type_desc is NULL for a catch-all.
 * visit returns non-zero to stop. Returns 0 when a try was visited, 1 when none covers pc. */
int dex_file_visit_handlers(const DexFile *dex, uint32_t method_idx, uint32_t pc,
                            int (*visit)(void *user, const char *type_desc, uint32_t address),
                            void *user);
const uint16_t *code_item_insns(const CodeItem *code, uint32_t *out_count);
uint16_t code_item_registers(const CodeItem *code);
uint16_t code_item_ins(const CodeItem *code);

int dex_file_method_at(const DexFile *dex, uint32_t method_idx,
                       const char **class_desc, const char **name, const char **proto);
/* Slot for a direct or static resolution of method_idx. NULL when the index is outside this DEX. */
ArtMethod **dex_file_resolved_method(DexFile *dex, uint32_t method_idx);
int dex_file_find_method(const DexFile *dex, const char *class_desc,
                         const char *name, const char *proto, uint32_t *out_method_idx);
const char *dex_file_superclass(const DexFile *dex, const char *class_desc);
/* Visits the interfaces named by class_desc. visit returns non-zero to stop.
 * Returns 0 when the class is in this DEX, 1 when it is not, and -1 when the list is malformed. */
int dex_file_visit_interfaces(const DexFile *dex, const char *class_desc,
                              int (*visit)(void *user, const char *iface), void *user);

struct DexDeclaredMethod {
    uint32_t method_idx;
    uint32_t access_flags;
    uint32_t code_off;
};

/* One element of class_def_item.static_values. DEX_ENCODED_NONE means the
 * field keeps its default zero or null. index is a string id for STRING. */
enum {
    DEX_ENCODED_NONE = 0,
    DEX_ENCODED_INT = 1,
    DEX_ENCODED_WIDE = 2,
    DEX_ENCODED_STRING = 3,
    DEX_ENCODED_NULL = 4
};

struct DexEncodedValue {
    int kind;
    int32_t i;
    int64_t j;
    uint32_t index;
};

struct DexField {
    const char *name;
    const char *type;
    uint32_t access_flags;
    int kind;
    struct DexEncodedValue value;
};

/* Class-file InnerClasses / EnclosingMethod, as dx writes them onto the class.
 * inner_name is NULL when the InnerClass annotation is present and its name is null. */
struct DexClassNesting {
    const char *descriptor;
    int has_inner_class;
    const char *inner_name;
    const char *enclosing_class;
    int has_enclosing_method;
    const char *method_class;
    const char *method_name;
    const char *method_proto;
};

const struct DexClassNesting *dex_file_class_nesting(const DexFile *dex, const char *descriptor);

/* One class_def decoded by class_def index. descriptor, superclass, field
 * names/types, interface descriptors, and nesting strings are borrowed from
 * the DEX. interfaces, statics, instances, and methods are owned by the
 * caller until dex_file_class_def_free(). Does not create an ArtClass. */
struct DexClassDef {
    const char *descriptor;
    const char *superclass;
    const char **interfaces;
    uint32_t interface_count;
    struct DexField *statics;
    uint32_t static_count;
    struct DexField *instances;
    uint32_t instance_count;
    struct DexDeclaredMethod *methods;
    uint32_t method_count;
    const struct DexClassNesting *nesting;
};

/* Reads one class definition. class_idx is the class_def index.
 * Returns 0 on success and -1 for invalid arguments or malformed data. */
int dex_file_read_class_def(const DexFile *dex, uint32_t class_idx, struct DexClassDef *out);
void dex_file_class_def_free(struct DexClassDef *def);

int dex_file_visit_classes(const DexFile *dex,
                           int (*visit)(void *user, const char *descriptor, const char *superclass,
                                        const struct DexField *statics, uint32_t static_count,
                                        const struct DexField *instances,
                                        uint32_t instance_count,
                                        const struct DexDeclaredMethod *methods,
                                        uint32_t method_count,
                                        const struct DexClassNesting *nesting),
                           void *user);
ArtField **dex_file_resolved_field(DexFile *dex, uint32_t field_idx);
int dex_file_field_at(const DexFile *dex, uint32_t field_idx,
                     const char **class_desc, const char **name, const char **type);
int dex_file_field_int(const DexFile *dex, uint32_t field_idx, int32_t *out_value);
const char *dex_file_string(const DexFile *dex, uint32_t string_idx);
const char *dex_file_type(const DexFile *dex, uint32_t type_idx);

size_t multi_dex_count(const Apk *apk);
int multi_dex_read(const Apk *apk, size_t index, uint8_t **out_bytes, size_t *out_size);

#endif
