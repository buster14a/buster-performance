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

union shape flip(union shape u);
union both pick(union both b, int which);
long double unwrap(int a, struct wrapped w, int b);
struct outer nest(int a, struct outer o, long double z);
struct tail more(struct tail t);
union narrow bump(union narrow n);
long double inner(int a, struct holder h, union twin t);
struct words flip_words(u64, u64) __asm__("flip");
u64 fold_words(u64, u64) __asm__("fold");
long first_stack(long, long, long, long, long, long, long, long) __asm__("first");
void* pick_memory(void*, long, long, long, long, long, long, long) __asm__("pick2");
long double unwrap_stack(int, int, long, long, long, long, u64, u64) __asm__("unwrap2");
void* bump_memory(void*, long, long, long, long, long, long, long) __asm__("bump2");
long double inner_stack(int, long, long, long, long, long, u64, u64, u64, u64) __asm__("inner2");
long run(long x)
{
    union shape u; u.f = x; u = flip(u);
    union both b; b.f = x; b = pick(b, 0);
    union both c; c.f = 0; c.i = x; c = pick(c, 1);
    struct wrapped w = { x + 0.5L };
    struct outer o; o.u.f = x; o = nest(3, o, 0.25L);
    struct tail t = { x, 3 }; t = more(t);
    unsigned long r = (unsigned long)(long)(u.f * 10) + (unsigned long)(long)(b.f * 100) * 31 + (unsigned long)c.i * 961 + (unsigned long)(unwrap(2, w, 1) * 4) * 29791 + (unsigned long)(o.u.f * 8) * 923521 + (unsigned long)(t.v * 16 + t.n) * 28629151;
    const struct words flipped = flip_words(0xc000000000000000ull, 0x4001);
    r = r * 1099511628211ul + flipped.low + flipped.high;
    r = r * 1099511628211ul + fold_words((u64)x, 7);
    r = r * 1099511628211ul + (unsigned long)first_stack(1, 2, 3, 4, 5, 6, x * 11, 8);
    union both made;
    made.f = 0;
    void* const where = pick_memory(&made, 1, 2, 3, 4, 5, 6, x * 13);
    r = r * 1099511628211ul + (unsigned long)made.i + (where == (void*)&made);
    r = r * 1099511628211ul + (unsigned long)(unwrap_stack(3, 4, 0, 0, 0, 0, 0xa000000000000000ull, 0x4001) * 2);
    union narrow n;
    n.f = 0;
    n.b = (int)x;
    n = bump(n);
    void* const there = bump_memory(&made, 1, 2, 3, 4, 5, 6, x * 3);
    r = r * 1099511628211ul + (unsigned long)n.b + (unsigned long)(made.i & 127) * 131 + (there == (void*)&made) * 17161ul;
    struct holder h = { { x + 0.25L } };
    union twin tw;
    tw.f = x;
    r = r * 1099511628211ul + (unsigned long)(inner(2, h, tw) * 4) + (unsigned long)(inner_stack(3, 0, 0, 0, 0, 0, 0xa000000000000000ull, 0x4001, 0xc000000000000000ull, 0x4000) * 2) * 31;
    return (long)r;
}
