int printf(const char *, ...);
typedef unsigned long pthread_t;
int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
int pthread_join(pthread_t, void **);
void pthread_exit(void *);
static void cl(int *p){ printf("cleanup %d\n", *p); }
static void *th(void *a){ int x __attribute__((cleanup(cl))) = 8; pthread_exit(0); return 0; }
int main(void){ pthread_t t; pthread_create(&t, 0, th, 0); pthread_join(t, 0); printf("done\n"); return 0; }
