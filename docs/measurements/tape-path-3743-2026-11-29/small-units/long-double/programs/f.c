typedef unsigned long long u64;
/* Records of 16 bytes that hold a long double, by the ABI's classes: a union with integers in both eightbytes is two
   general registers'; one with integers in the first alone is memory's, as is a record that is the long double and
   nothing else (which this path doesn't return); a longer record is memory's by its size. */
union shape { long double f; struct { u64 m; unsigned short se; } i; };
union both { long double f; long i; };
struct wrapped { long double v; };
struct outer { union shape u; };
struct tail { long double v; int n; };
struct words { u64 low; u64 high; };
union narrow { long double f; int b : 7; };          /* an integer in the first eightbyte alone, as a bit-field */
struct holder { struct wrapped w; };                 /* long doubles and nothing else, a level down and in an array */
union twin { long double f; long double g[1]; };
static union shape flip(union shape u) { u.i.se ^= 0x8000; return u; }
static u64 fold(union shape u) { return u.i.m * 3 + u.i.se; }
static long first(union both b) { return b.i; }
static union both pick(union both b, int which) { if (which) b.i += 1; else b.f = b.f * 3; return b; }
static long double unwrap(int a, struct wrapped w, int b) { return w.v * a + b; }
static struct outer nest(int a, struct outer o, long double z) { o.u.f = o.u.f * a + z; return o; }
static struct tail more(struct tail t) { t.v = t.v * 2; t.n += 1; return t; }
static union narrow bump(union narrow n) { n.b += 9; return n; }
static long double inner(int a, struct holder h, union twin t) { return h.w.v * a + t.g[0]; }
/* The same functions called as the classes say their arguments and results travel. */
typedef struct words (*in_registers)(u64, u64);
typedef u64 (*words_in_registers)(u64, u64);
typedef long (*on_the_stack)(long, long, long, long, long, long, long, long);
typedef void* (*result_in_memory)(void*, long, long, long, long, long, long, long);
typedef long double (*wrapped_on_the_stack)(int, int, long, long, long, long, u64, u64);
typedef long double (*two_on_the_stack)(int, long, long, long, long, long, u64, u64, u64, u64);
long run(long x)
{
    union shape u; u.f = x; u = flip(u);
    union both b; b.f = x; b = pick(b, 0);
    union both c; c.f = 0; c.i = x; c = pick(c, 1);
    struct wrapped w = { x + 0.5L };
    struct outer o; o.u.f = x; o = nest(3, o, 0.25L);
    struct tail t = { x, 3 }; t = more(t);
    unsigned long r = (unsigned long)(long)(u.f * 10) + (unsigned long)(long)(b.f * 100) * 31 + (unsigned long)c.i * 961 + (unsigned long)(unwrap(2, w, 1) * 4) * 29791 + (unsigned long)(o.u.f * 8) * 923521 + (unsigned long)(t.v * 16 + t.n) * 28629151;
    const struct words flipped = ((in_registers)flip)(0xc000000000000000ull, 0x4001);
    r = r * 1099511628211ul + flipped.low + flipped.high;
    r = r * 1099511628211ul + ((words_in_registers)fold)((u64)x, 7);
    r = r * 1099511628211ul + (unsigned long)((on_the_stack)first)(1, 2, 3, 4, 5, 6, x * 11, 8);
    union both made;
    made.f = 0;
    void* const where = ((result_in_memory)pick)(&made, 1, 2, 3, 4, 5, 6, x * 13);
    r = r * 1099511628211ul + (unsigned long)made.i + (where == (void*)&made);
    r = r * 1099511628211ul + (unsigned long)(((wrapped_on_the_stack)unwrap)(3, 4, 0, 0, 0, 0, 0xa000000000000000ull, 0x4001) * 2);
    union narrow n;
    n.f = 0;
    n.b = (int)x;
    n = bump(n);
    void* const there = ((result_in_memory)bump)(&made, 1, 2, 3, 4, 5, 6, x * 3);
    r = r * 1099511628211ul + (unsigned long)n.b + (unsigned long)(made.i & 127) * 131 + (there == (void*)&made) * 17161ul;
    struct holder h = { { x + 0.25L } };
    union twin tw;
    tw.f = x;
    r = r * 1099511628211ul + (unsigned long)(inner(2, h, tw) * 4) + (unsigned long)(((two_on_the_stack)inner)(3, 0, 0, 0, 0, 0, 0xa000000000000000ull, 0x4001, 0xc000000000000000ull, 0x4000) * 2) * 31;
    return (long)r;
}
