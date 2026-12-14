#include "abi.h"
union shape flip(union shape u) { u.i.se ^= 0x8000; return u; }
struct tail more(struct tail t) { t.v = t.v * 2; t.n += 1; return t; }
union both pick(union both b, int which) { if (which) b.i += 1; else b.f = b.f * 3; return b; }
long double unwrap(int a, struct wrapped w, int b) { return w.v * a + b; }
struct outer nest(int a, struct outer o, long double z) { o.u.f = o.u.f * a + z; return o; }
union bytes mark(union bytes x, int i) { x.b[i] ^= 1; return x; }
union half lower(union half h, long k) { h.low += (int)k; return h; }
long double mixed(union shape a, struct wrapped w, union both b, struct tail t, union shape c, int i, union half h, long double z)
{
    return a.f + w.v * 2 + b.f * 3 + t.v * 4 + t.n * 5 + c.f * 6 + i * 7 + h.f * 8 + z * 9;
}
