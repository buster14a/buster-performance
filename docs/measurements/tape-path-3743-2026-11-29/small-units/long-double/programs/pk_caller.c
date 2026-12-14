#include "pk.h"
int printf(const char*, ...);
int main(void)
{
    struct p1 a = { 1, 2 }; a = f1(a, 10);
    struct p2 b = { 3, 4 }; b = f2(b, 20);
    struct p3 c = { 5, 6 }; c = f3(c, 30);
    struct p4 d = { 7, 8.5 }; d = f4(d, 40);
    struct p5 e = { 9, 10 }; e = f5(e, 50);
    struct p6 f = { 11.5, 12.5f }; f = f6(f, 60);
    struct p7 g = { 13, 14, 15, 16.5f, 17.5 }; g = f7(g, 70);
    struct p8 h = { { 18, 19 }, 20 }; h = f8(h, 80);
    struct p9 i = { { 21, 22, 23 }, 24 }; i = f9(i, 90);
    union u1 u; u.i = 25; u = g1(u, 100);
    printf("%d %d | %d %d | %ld %d | %d %g | %d %d | %g %g | %g | %d %d | %d | %d\n", a.a, a.b, b.c, b.b, c.a, c.c, d.c, d.d, e.a, e.b, f.d, (double)f.f, g.d, h.inner.b, h.tail, i.s, u.i);
    return 0;
}
