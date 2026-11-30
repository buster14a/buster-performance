#include "pk.h"
struct p1 f1(struct p1 x, int k) { x.a += x.b + k; return x; }
struct p2 f2(struct p2 x, int k) { x.b += x.c + k; return x; }
struct p3 f3(struct p3 x, int k) { x.a += x.c + k; return x; }
struct p4 f4(struct p4 x, int k) { x.d += x.c + k; return x; }
struct p5 f5(struct p5 x, int k) { x.b += x.a + k; return x; }
struct p6 f6(struct p6 x, int k) { x.d += x.f + k; return x; }
struct p7 f7(struct p7 x, int k) { x.d += x.f + x.s + x.c + x.e + k; return x; }
struct p8 f8(struct p8 x, int k) { x.inner.b += x.tail + k; return x; }
struct p9 f9(struct p9 x, int k) { x.s += x.c[1] + k; return x; }
union u1 g1(union u1 x, int k) { x.i += k; return x; }
