#include "abi.h"
int printf(const char*, ...);
int main(void)
{
    union shape u; u.f = 2.5L; u = flip(u);
    struct tail t = { 1.25L, 7 }; t = more(t);
    union both b; b.f = 1.5L; b = pick(b, 0); union both b2; b2.f = 0; b2.i = 41; b2 = pick(b2, 1);
    struct wrapped w = { 3.5L };
    struct outer o; o.u.f = 1.5L; o = nest(3, o, 0.25L);
    union bytes y; y.f = 1.0L; y = mark(y, 7);
    union half h; h.f = 1.0L; h = lower(h, 5);
    printf("%Lg %Lg %d %Lg %ld %Lg %Lg %La %La\n", u.f, t.v, t.n, b.f, b2.i, unwrap(2, w, 1), o.u.f, y.f, h.f);
    printf("%Lg\n", mixed(u, w, b, t, o.u, 9, h, 0.5L));
    return 0;
}
