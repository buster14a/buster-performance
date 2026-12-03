#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>

static pthread_key_t keys[PTHREAD_KEYS_MAX];
static unsigned destroyed;

static void destroy(void *p)
{
    if (p == &destroyed) ++destroyed;
}

static void *worker(void *p)
{
    if (pthread_getspecific(keys[0]) != NULL || pthread_setspecific(keys[0], p) != 0) return (void *)1;
    return pthread_getspecific(keys[0]) == p ? NULL : (void *)1;
}

int main(void)
{
    static unsigned parent;
    unsigned created = 0;
    for (unsigned round = 0; round < 4; ++round) {
        for (unsigned j = 0; j < PTHREAD_KEYS_MAX; ++j) {
            if (pthread_key_create(&keys[j], j == 0 ? destroy : NULL) != 0) return 2;
            ++created;
            if (pthread_getspecific(keys[j]) != NULL) return 3;
        }
        pthread_key_t extra;
        if (pthread_key_create(&extra, NULL) != EAGAIN || pthread_setspecific(keys[0], &parent) != 0) return 4;
        for (unsigned j = 0; j < 8; ++j) {
            pthread_t thread;
            void *result;
            if (pthread_create(&thread, NULL, worker, &destroyed) != 0 ||
                pthread_join(thread, &result) != 0 || result != NULL || pthread_getspecific(keys[0]) != &parent) return 5;
        }
        for (unsigned j = 0; j < PTHREAD_KEYS_MAX; ++j) if (pthread_key_delete(keys[j]) != 0) return 6;
    }
    printf("%u keys created, %u thread destructors\n", created, destroyed);
    return destroyed != 32;
}
