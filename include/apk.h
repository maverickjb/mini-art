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

typedef struct XmlView XmlView;

struct XmlView {
    int kind;
    int horizontal;
    uint32_t id;
    uint32_t constraint_top;
    uint32_t constraint_bottom;
    uint32_t constraint_left;
    uint32_t constraint_right;
    char *name;
    char *text;
    XmlView *child;
    XmlView *next;
};

enum {
    XML_VIEW_CONTAINER = 0,
    XML_VIEW_TEXT = 1,
    XML_VIEW_BUTTON = 2
};

int binary_xml_views(const uint8_t *xml, size_t size, XmlView **out);
void xml_view_free(XmlView *view);

typedef struct ResourceTable ResourceTable;

ResourceTable *resource_table_open(const uint8_t *arsc, size_t size);
void resource_table_close(ResourceTable *table);
const char *resource_table_string(const ResourceTable *table, uint32_t res_id);
int resource_table_check(const uint8_t *arsc, size_t size);

#endif
