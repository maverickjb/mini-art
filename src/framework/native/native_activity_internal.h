#ifndef MINI_ART_NATIVE_ACTIVITY_INTERNAL_H
#define MINI_ART_NATIVE_ACTIVITY_INTERNAL_H

#include "native_internal.h"

Runtime *native_activity_runtime(void);
void native_activity_mark_content_open(void);

void native_views_reset(void);
/* TextView.text / Button.text CharSequence. Caller frees utf8. */
char *native_views_text_utf8(const JavaObject *object);

/*
 * Mirror an inflated Java View tree onto PlatformView nodes.
 * Reads layout/style from Java fields (LayoutParams, gravity, …); does not inflate.
 */
void platform_sync_tree(Runtime *rt, void *parent, JavaObject *root);
/* Push one mapped view's display fields (text/color) after Java mutate + invalidate. */
void platform_sync_view_display(JavaObject *view);

int native_register_inflate(Runtime *rt);
int native_register_content(Runtime *rt);
/* Build the Java view tree for a parsed layout root (caller frees xml). */
int native_inflate_xml_root(Runtime *rt, const XmlView *root, JavaObject **out);

#endif
