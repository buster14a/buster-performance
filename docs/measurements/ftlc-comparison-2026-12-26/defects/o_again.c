#include <stdio.h>
/* C17 6.2.4p6: the object lives on when goto runs its declaration again, so the list reads its old value. */
typedef union { long l; struct { int a, b; } p; } U;
typedef struct { char t; struct { int a, b; } p[2]; double d; } M;
int main(void) { int n = 0; long s = 0;
again:; U u = { .p = { n ? u.p.b + 10 : 1, 7 } }; M m = { 'a', { { n ? m.p[1].b + 10 : 1, 2 }, { 3, 7 } }, 2.5 };
  s = s * 100 + u.p.a; s = s * 100 + m.p[0].a; if (++n < 3) goto again; printf("%ld\n", s); }
