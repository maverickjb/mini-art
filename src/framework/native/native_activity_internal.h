#ifndef MINI_ART_NATIVE_ACTIVITY_INTERNAL_H
#define MINI_ART_NATIVE_ACTIVITY_INTERNAL_H

#include "native_internal.h"

Runtime *native_activity_runtime(void);
void native_activity_mark_content_open(void);

void native_views_reset(void);
void native_views_remember(JavaObject *object);
JavaObject *native_views_find(uint32_t id);
int native_views_count(void);

int native_register_inflate(Runtime *rt);
int native_register_content(Runtime *rt);

#endif
