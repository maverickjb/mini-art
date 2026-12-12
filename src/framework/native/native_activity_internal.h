#ifndef MINI_ART_NATIVE_ACTIVITY_INTERNAL_H
#define MINI_ART_NATIVE_ACTIVITY_INTERNAL_H

#include "native_internal.h"

Runtime *native_activity_runtime(void);
void native_activity_mark_content_open(void);

void native_views_reset(void);
void native_views_remember(JavaObject *object);
JavaObject *native_views_find(uint32_t id);
int native_views_count(void);
void native_views_set_widget(JavaObject *object, void *widget);
void *native_views_widget(const JavaObject *object);
int native_views_set_id(JavaObject *object, uint32_t id);
int native_views_has_id(const JavaObject *object, uint32_t id);
/* TextView.text / Button.text CharSequence. Caller frees utf8. */
int native_views_set_text(Runtime *rt, JavaObject *object, const char *text);
char *native_views_text_utf8(const JavaObject *object);

int native_register_inflate(Runtime *rt);
int native_register_content(Runtime *rt);
/* Build the Java view tree for a parsed layout root (caller frees xml). */
int native_inflate_xml_root(Runtime *rt, const XmlView *root, JavaObject **out);

#endif
