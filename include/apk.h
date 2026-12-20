#ifndef MINI_ART_APK_H
#define MINI_ART_APK_H

#include <stddef.h>
#include <stdint.h>

typedef struct Apk Apk;

Apk *apk_open(const char *path);
void apk_close(Apk *apk);
const char *apk_path(const Apk *apk);

const char *apk_launcher_activity(const Apk *apk);
const char *apk_package_name(const Apk *apk);
uint32_t apk_activity_theme(const Apk *apk);
size_t apk_dex_count(const Apk *apk);
int apk_read_dex(const Apk *apk, size_t index, uint8_t **out_bytes, size_t *out_size);

int apk_read_entry(const Apk *apk, const char *name, uint8_t **out_bytes, size_t *out_size);

int binary_xml_find_launcher(const uint8_t *xml, size_t size, char *out, size_t out_cap,
                              char *package_out, size_t package_cap);
/* Launcher activity theme, else application theme. 0 when the manifest has none. */
int binary_xml_activity_theme(const uint8_t *xml, size_t size, uint32_t *theme_out);

/*
 * Inflate boundary: docs/inflate-boundary.md
 *
 * C owns binary XML decode only (AOSP ResXMLTree / XmlBlock role).
 * XmlView is an element + raw/typed attr list — not a View and not LayoutParams.
 */
typedef struct XmlAttr XmlAttr;
typedef struct XmlView XmlView;

/* One compiled XML attribute (aapt Res_value), local name only for now. */
struct XmlAttr {
    char *name;
    uint32_t attr_id;   /* resource id from the XML resource map, or 0 */
    uint8_t value_type; /* android Res_value.type */
    uint32_t data;      /* android Res_value.data */
    char *string_value; /* pool string when value_type is TYPE_STRING; else NULL */
};

struct XmlView {
    char *name;
    XmlAttr *attrs;
    size_t attr_count;
    /* Parse-tree links only. Freed after inflate; not the live Java View hierarchy. */
    XmlView *child;
    XmlView *next;
};

/* Decode binary layout XML into an element/attr tree (not live Views). */
int binary_xml_views(const uint8_t *xml, size_t size, XmlView **out);
void xml_view_free(XmlView *view);

typedef struct ResourceTable ResourceTable;

/* One entry in a style/theme bag (ResTable_map). */
typedef struct ResourceStyleEntry {
    uint32_t attr_id; /* e.g. 0x01010098 = android:textColor */
    uint8_t value_type;
    uint32_t data;
} ResourceStyleEntry;

ResourceTable *resource_table_open(const uint8_t *arsc, size_t size);
void resource_table_close(ResourceTable *table);
const char *resource_table_string(const ResourceTable *table, uint32_t res_id);
/* Simple Res_value lookup (color/dimen/string data). Returns 0 on hit. */
int resource_table_value(const ResourceTable *table, uint32_t res_id, uint8_t *value_type,
                         uint32_t *data);
/*
 * Style bag lookup. entries remain owned by the table.
 * parent is 0 when the style has no parent. Returns 0 on hit.
 */
int resource_table_style(const ResourceTable *table, uint32_t style_id, uint32_t *parent,
                         const ResourceStyleEntry **entries, size_t *count);
int resource_table_check(const uint8_t *arsc, size_t size);

#endif
