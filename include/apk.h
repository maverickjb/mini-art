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
size_t apk_dex_count(const Apk *apk);
int apk_read_dex(const Apk *apk, size_t index, uint8_t **out_bytes, size_t *out_size);

int apk_read_entry(const Apk *apk, const char *name, uint8_t **out_bytes, size_t *out_size);

int binary_xml_find_launcher(const uint8_t *xml, size_t size, char *out, size_t out_cap,
                              char *package_out, size_t package_cap);

/*
 * Inflate boundary: docs/inflate-boundary.md
 *
 * C owns binary XML decode only (AOSP XmlBlock / ResXMLTree role). It must not
 * construct Views or apply Framework layout policy.
 *
 * XmlView is a TEMPORARY decode bag: typed layout/text fields and XML_VIEW_*
 * kinds are delete targets. Do not add new attr fields or widget kinds here —
 * next attrs go through AttributeSet-shaped access (see that doc).
 */
typedef struct XmlView XmlView;

struct XmlView {
    /* DELETE TARGET: parser View-class policy; use Java createViewFromTag. */
    int kind;
    int horizontal;
    uint32_t id;
    uint32_t constraint_top;
    uint32_t constraint_bottom;
    uint32_t constraint_left;
    uint32_t constraint_right;
    /* DELETE TARGET: Framework-typed attrs — replace with raw/typed attr list. */
    int32_t layout_width;
    int32_t layout_height;
    int32_t margin_left;
    int32_t margin_top;
    int32_t margin_right;
    int32_t margin_bottom;
    int32_t padding_left;
    int32_t padding_top;
    int32_t padding_right;
    int32_t padding_bottom;
    int32_t gravity;
    int32_t text_color;
    float text_size;
    float weight;
    uint32_t background;
    int has_gravity;
    int has_text_color;
    int has_text_size;
    int has_background;
    int has_weight;
    char *name;
    char *text;
    /* Parse-tree links only. Freed after inflate; not the live Java View hierarchy. */
    XmlView *child;
    XmlView *next;
};

/* DELETE TARGET: widget class hints in the decoder. */
enum {
    XML_VIEW_CONTAINER = 0,
    XML_VIEW_TEXT = 1,
    XML_VIEW_BUTTON = 2
};

/* Frozen path: decode binary layout XML into XmlView. Not live Views.
 * Target API: pull parser + per-tag attr access (docs/inflate-boundary.md). */
int binary_xml_views(const uint8_t *xml, size_t size, XmlView **out);
void xml_view_free(XmlView *view);

typedef struct ResourceTable ResourceTable;

ResourceTable *resource_table_open(const uint8_t *arsc, size_t size);
void resource_table_close(ResourceTable *table);
const char *resource_table_string(const ResourceTable *table, uint32_t res_id);
int resource_table_check(const uint8_t *arsc, size_t size);

#endif
