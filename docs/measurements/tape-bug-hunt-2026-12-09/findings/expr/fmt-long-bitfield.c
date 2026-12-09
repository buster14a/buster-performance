int printf(const char *, ...);
struct S { long a : 33; unsigned long b : 40; };
void f(struct S *s) { printf("%d %u\n", s->a, s->b); }
