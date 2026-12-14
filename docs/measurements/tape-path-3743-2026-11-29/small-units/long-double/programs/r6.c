/* Records that share a long double's bytes with something else: passed and returned in memory. */
typedef unsigned long long u64;
union shape { long double f; struct { u64 m; unsigned short se; } i; };
struct tail { long double v; int n; };
union shape flip(union shape u) { u.i.se ^= 0x8000; return u; }
struct tail more(struct tail t) { t.v = t.v * 2; t.n += 1; return t; }
long run(long x)
{
    union shape u; u.f = x; u = flip(u);
    struct tail t = { x, 3 }; t = more(t);
    return (long)(u.f * 10) + (long)t.v * 1000 + t.n;
}
