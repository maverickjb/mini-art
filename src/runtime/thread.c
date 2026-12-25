#include "runtime.h"
#include "runtime_internal.h"

#include <pthread.h>
#include <stdlib.h>

struct ArtThread {
    Runtime *runtime;
    pthread_t os_thread;
    JavaObject *pending_exception;
    int java_depth;
    struct ArtThread *next;
};

static pthread_key_t thread_key;
static pthread_once_t thread_key_once = PTHREAD_ONCE_INIT;
static int thread_key_ready;

static void list_remove_locked(Runtime *rt, ArtThread *thread)
{
    ArtThread **cursor;

    if (rt == NULL || thread == NULL) {
        return;
    }
    cursor = &rt->threads;
    while (*cursor != NULL) {
        if (*cursor == thread) {
            *cursor = thread->next;
            thread->next = NULL;
            return;
        }
        cursor = &(*cursor)->next;
    }
}

static void destroy_thread_record(ArtThread *thread)
{
    Runtime *rt;

    if (thread == NULL) {
        return;
    }
    rt = thread->runtime;
    if (rt != NULL && rt->threads_lock_ready) {
        pthread_mutex_lock(&rt->threads_lock);
        list_remove_locked(rt, thread);
        pthread_mutex_unlock(&rt->threads_lock);
    }
    thread->pending_exception = NULL;
    thread->runtime = NULL;
    free(thread);
}

static void thread_key_destructor(void *value)
{
    /* The OS thread exited without an explicit detach. Drop the record so TLS
     * cannot keep a dangling ArtThread after this callback returns. */
    destroy_thread_record(value);
}

static void thread_key_init(void)
{
    if (pthread_key_create(&thread_key, thread_key_destructor) == 0) {
        thread_key_ready = 1;
    }
}

static int ensure_thread_key(void)
{
    pthread_once(&thread_key_once, thread_key_init);
    return thread_key_ready ? 0 : -1;
}

ArtThread *art_thread_current(void)
{
    if (ensure_thread_key() != 0) {
        return NULL;
    }
    return pthread_getspecific(thread_key);
}

Runtime *art_thread_runtime(const ArtThread *thread)
{
    if (thread == NULL) {
        return NULL;
    }
    return thread->runtime;
}

ArtThread *art_thread_attach(Runtime *rt)
{
    ArtThread *self;
    ArtThread *thread;

    if (rt == NULL || !rt->threads_lock_ready || ensure_thread_key() != 0) {
        return NULL;
    }
    self = pthread_getspecific(thread_key);
    if (self != NULL) {
        return self->runtime == rt ? self : NULL;
    }

    thread = calloc(1, sizeof(*thread));
    if (thread == NULL) {
        return NULL;
    }
    thread->runtime = rt;
    thread->os_thread = pthread_self();
    thread->pending_exception = NULL;

    pthread_mutex_lock(&rt->threads_lock);
    thread->next = rt->threads;
    rt->threads = thread;
    pthread_mutex_unlock(&rt->threads_lock);

    if (pthread_setspecific(thread_key, thread) != 0) {
        pthread_mutex_lock(&rt->threads_lock);
        list_remove_locked(rt, thread);
        pthread_mutex_unlock(&rt->threads_lock);
        free(thread);
        return NULL;
    }
    return thread;
}

int art_thread_detach(Runtime *rt)
{
    ArtThread *self;

    if (rt == NULL || ensure_thread_key() != 0) {
        return -1;
    }
    self = pthread_getspecific(thread_key);
    if (self == NULL) {
        return 0;
    }
    if (self->runtime != rt || self->java_depth != 0) {
        return -1;
    }
    if (pthread_setspecific(thread_key, NULL) != 0) {
        return -1;
    }
    destroy_thread_record(self);
    return 0;
}

void art_thread_enter_java(ArtThread *thread)
{
    if (thread != NULL) {
        thread->java_depth++;
    }
}

void art_thread_leave_java(ArtThread *thread)
{
    if (thread != NULL && thread->java_depth > 0) {
        thread->java_depth--;
    }
}

void art_thread_set_pending_exception(ArtThread *thread, JavaObject *exception)
{
    if (thread != NULL) {
        thread->pending_exception = exception;
    }
}

JavaObject *art_thread_pending_exception(const ArtThread *thread)
{
    if (thread == NULL) {
        return NULL;
    }
    return thread->pending_exception;
}

void runtime_visit_thread_roots(Runtime *rt, void (*visitor)(JavaObject *object, void *cookie),
                                void *cookie)
{
    ArtThread *thread;

    if (rt == NULL || visitor == NULL || !rt->threads_lock_ready) {
        return;
    }
    pthread_mutex_lock(&rt->threads_lock);
    for (thread = rt->threads; thread != NULL; thread = thread->next) {
        if (thread->pending_exception != NULL) {
            visitor(thread->pending_exception, cookie);
        }
    }
    pthread_mutex_unlock(&rt->threads_lock);
}

void runtime_detach_all_threads(Runtime *rt)
{
    ArtThread *thread;
    ArtThread *self;

    if (rt == NULL || !rt->threads_lock_ready) {
        return;
    }
    self = art_thread_current();
    if (self != NULL && self->runtime == rt) {
        pthread_setspecific(thread_key, NULL);
    }

    pthread_mutex_lock(&rt->threads_lock);
    thread = rt->threads;
    rt->threads = NULL;
    pthread_mutex_unlock(&rt->threads_lock);

    while (thread != NULL) {
        ArtThread *next = thread->next;

        thread->pending_exception = NULL;
        thread->runtime = NULL;
        thread->next = NULL;
        free(thread);
        thread = next;
    }
}
