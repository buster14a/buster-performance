typedef unsigned long long u64;
union ld { long double f; struct { u64 m; unsigned short se; } i; };
struct point { long double x, y; int n; };
struct table { struct point p[3]; long double* q; };
static unsigned long bits(long double v) { union ld u; u.f = v; return (unsigned long)(u.i.m ^ (u.i.m >> 31)) + u.i.se * 131ul; }
long double forms[8] = { 0.5L, 1.L, .5L, 1e4000L, 0x1.8p0L, 1e-4940L, -0.0L, 3.14159265358979323846264338327950288L };
static const long double folded = (1.0L + 2) * 3 - 4 / 8.0L + (long double)(int)2.9L + (double)1.1L + -(-2.5L) + (1.0L < 2.0L);
static double from_wide = 1.1L;
static float from_wide_f = 1.1L;
static int from_wide_i = 2.9L;
static unsigned char from_wide_c = 250.5L;
static long double from_int = 7, from_float = 1.5f, from_double = 2.25;
static _Bool from_wide_b = 0.1L;
static struct point origin = { 1.5L, -2, 3 };
static long double grid[2][2] = { { 1, 2 }, { 3, 4.5L } };
static long double counter(void) { static long double acc = 0.25L; acc = acc * 2 + 1; return acc; }
static long double through(struct table* t, int i) { t->p[i].x += t->p[i - 1].y; t->p[i].y = t->p[i].x * *t->q; return t->p[i].y - t->p[i].n; }
static long double mixes(long double* p, int i, unsigned u, signed char c, float f) { p[i] += u; p[i] *= c; p[i] -= f; p[i] /= u; return p[i] + p[i - 1]; }
static long double steps(long double* p) { long double a = (*p)++; long double b = ++*p; long double c = (*p)--; long double d = --*p; return a + 10 * b + 100 * c + 1000 * d; }
static long double choose(int c, long double a, int i, double d)
{
    long double r = c ? a : a + 1;
    r += c ? a : i;
    r += c ? a : d;
    r += (1 ? a : i) + (0 ? a : i) + (1 ? i : a) + (0 ? i : a);
    r += (1 ? 7 : a) / 2 + (0 ? a : 9) / 2 + sizeof(1 ? i : a);         /* a constant condition's arm is a long double too */
    r += c > 1 ? (c > 2 ? a * 2 : a * 3) : (c > 0 ? a * 5 : a * 7);
    return r;
}
long run(long x)
{
    unsigned long r = 0;
    for (int i = 0; i < 8; i += 1) r = r * 31 + bits(forms[i]);
    r = r * 31 + bits(folded) + bits(from_int) * 3 + bits(from_float) * 5 + bits(from_double) * 7;
    r = r * 31 + (unsigned long)(from_wide * 1e15) + (unsigned long)(from_wide_f * 1e6f) * 3 + (unsigned long)from_wide_i * 5 + from_wide_c * 7ul + from_wide_b * 11ul;
    r = r * 31 + bits(origin.x) + bits(origin.y) * 3 + bits(grid[x & 1][(x >> 1) & 1]) * 5 + bits(grid[1][1] + grid[0][0]) * 7;
    r = r * 31 + bits(counter()) + bits(counter()) * 3;
    long double m = 1.5L;
    struct table t = { { { 1, 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 } }, &m };
    r = r * 31 + bits(through(&t, 1)) + bits(through(&t, 2)) * 3 + bits(t.p[2].x) * 5;
    long double v = x;
    r = r * 31 + bits(steps(&v)) + bits(v) * 3;
    for (int c = 0; c < 4; c += 1) r = r * 31 + bits(choose(c, v + 0.5L, 3, 2.5));
    long double pair[2] = { 1.5L, v };
    r = r * 31 + bits(mixes(pair, 1, 3000000000u, -7, 0.25f)) + bits(pair[1]) * 3;
    long double local[4] = { x, 2.5L };
    struct point here = { 1.5L, x };
    r = r * 31 + bits(local[0] + local[1] + local[2] + local[3] + here.x + here.y + here.n);
    long double first, second;
    first = second = v * 2;
    r = r * 31 + bits(first + second) + bits((v += 1, v * 2)) * 3;
    long double* p = &first;
    *p *= *p;
    p[0] -= 0.125L;
    r = r * 31 + bits(first) + (unsigned long)_Generic(first + 1, long double: 13, default: 17) + (unsigned long)_Generic(1.0L, long double: 19, default: 23);
    return (long)r;
}
