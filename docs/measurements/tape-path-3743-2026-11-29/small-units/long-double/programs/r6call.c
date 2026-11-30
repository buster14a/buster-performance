#include <stdio.h>
typedef unsigned long long u64;
union shape { long double f; struct { u64 m; unsigned short se; } i; };
struct tail { long double v; int n; };
union shape flip(union shape u);
struct tail more(struct tail t);
int main(void) { union shape u; u.f = 2.5L; u = flip(u); struct tail t = { 1.25L, 7 }; t = more(t); printf("%Lg %Lg %d\n", u.f, t.v, t.n); return 0; }
