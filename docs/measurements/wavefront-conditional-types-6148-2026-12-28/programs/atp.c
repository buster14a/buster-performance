int printf(const char *, ...);
#define STEP(e) (int)((char *)((e) + 1) - (char *)(e))
__attribute__((noinline)) int f(int c, _Atomic(int *) *a, int *b, long *l, void *v, int *volatile *vp) {
  return STEP(c ? *a : b) * 1000 + STEP(c ? *a : l) * 100 + STEP(c ? *a : (void *)0) * 10 + STEP(c ? (void *)0 : *a) + STEP(c ? *vp : v) * 10000 + *(c ? *a : b) * 1000000 + *(c ? (void *)0 : *vp) * 10000000; }
struct late *g(int c, struct late *p, void *q) { return c ? p : q; }
__attribute__((noinline)) int h(int c, struct late *p); struct late { int a, b; };
int h(int c, struct late *p) { return (c ? (void *)0 : p)->b + STEP(c ? p : (void *)0); }
static inline int in(int c, int *p) { return *(c ? (void *)0 : p) + STEP(c ? p : (void *)p); }
int k(int *p) { return in(0, p) + in(p == 0, p + 1); }
int main(void) { int i[2] = { 3, 4 }; _Atomic(int *) a = i; int *volatile vp = i; struct late s = { 5, 6 }; printf("%d %d %d\n", f(0, &a, i, (long *)i, i, &vp), h(0, &s), k(i)); return 0; }
