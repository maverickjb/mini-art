#ifndef MINI_ART_NATIVE_ACTIVITY_INTERNAL_H
#define MINI_ART_NATIVE_ACTIVITY_INTERNAL_H

#include "native_internal.h"

Runtime *native_activity_runtime(void);
void native_activity_mark_content_open(void);

void native_views_reset(void);
/* TextView.text / Button.text CharSequence. Caller frees utf8. */
char *native_views_text_utf8(const JavaObject *object);

/*
 * platform_sync: post-inflate display bind only (docs/inflate-boundary.md).
 * Must not parse XML, construct Views, or invent LayoutParams.
 */
void platform_sync_tree(Runtime *rt, void *parent, JavaObject *root);
/* Copy Java mLeft/mTop/mRight/mBottom onto mapped LVGL objects. Layout is NONE. */
void platform_mirror_frames(Runtime *rt, JavaObject *root);
/* Push one mapped view's display fields (text/color) after Java mutate + invalidate. */
void platform_sync_view_display(JavaObject *view);
/*
 * Ask Java to attach the content root to ViewRootImpl, measure, layout, and
 * mirror. Later requestLayout calls repeat that traversal. C does not compute
 * those frames.
 */
void native_layout_content(Runtime *rt, JavaObject *root);
/* Mirror the Java Window background color onto the platform screen. */
void native_apply_window_background(Runtime *rt, JavaObject *activity, void *screen);

int native_register_inflate(Runtime *rt);
int native_register_content(Runtime *rt);
/* DELETE TARGET: C-owned XmlView → Java tree; Java LayoutInflater should own this. */
int native_inflate_xml_root(Runtime *rt, const XmlView *root, JavaObject **out);
/* Same as above but use Activity's LayoutInflater so Factory2 is honored. */
int native_inflate_xml_root_with_inflater(Runtime *rt, const XmlView *root, JavaObject *inflater,
                                          JavaObject **out);

#endif
