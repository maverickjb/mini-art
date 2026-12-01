#include "runtime.h"

#include <stdlib.h>

struct ArtThread {
    JavaObject *exception;
};

ArtThread *thread_attach(void)
{
    return calloc(1, sizeof(ArtThread));
}

void thread_detach(ArtThread *thread)
{
    free(thread);
}

void thread_set_exception(ArtThread *thread, JavaObject *exception)
{
    if (thread != NULL) {
        thread->exception = exception;
    }
}

JavaObject *thread_exception(const ArtThread *thread)
{
    if (thread == NULL) {
        return NULL;
    }
    return thread->exception;
}
