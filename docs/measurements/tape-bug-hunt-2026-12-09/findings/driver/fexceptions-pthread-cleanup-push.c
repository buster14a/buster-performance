#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
static void cl(int *p){ printf("cleanup %d\n", *p); fflush(stdout); }
static void h(void *p){ printf("handler %s\n", (char*)p); fflush(stdout); }
static void *th(void *a){ int x __attribute__((cleanup(cl))) = 7; pthread_cleanup_push(h, "pushed"); for (;;) { sleep(1); pthread_testcancel(); } pthread_cleanup_pop(0); return 0; }
static void *th2(void *a){ int x __attribute__((cleanup(cl))) = 8; pthread_exit(0); return 0; }
int main(void){ pthread_t t; pthread_create(&t, 0, th, 0); usleep(100000); pthread_cancel(t); pthread_join(t, 0); pthread_create(&t, 0, th2, 0); pthread_join(t, 0);
#ifdef __EXCEPTIONS
 puts("__EXCEPTIONS");
#endif
 puts("done"); return 0; }
