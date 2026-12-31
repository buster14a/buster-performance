// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// A request to start a second thread must fail the whole comparison. Returning
// an error would let the driver silently take a fallback and defeat the check.
#include <pthread.h>
#include <unistd.h>

int __wrap_pthread_create(pthread_t *id, const pthread_attr_t *attr, void *(*function)(void *), void *context)
{
    (void)id;
    (void)attr;
    (void)function;
    (void)context;
    _exit(97);
}

#ifdef NEGATIVE_CONTROL
static void *identity(void *p) { return p; }
int main(void)
{
    pthread_t worker;
    if (pthread_create(&worker, NULL, identity, NULL) != 0) return 1;
    return pthread_join(worker, NULL);
}
#endif
