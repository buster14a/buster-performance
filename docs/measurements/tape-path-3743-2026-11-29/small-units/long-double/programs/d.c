typedef unsigned long long u64;
typedef __builtin_va_list va_list;
union ld { long double f; struct { u64 m; unsigned short se; } i; };
struct pair { int a; long double x; char c; };
static unsigned long bits(long double v) { union ld u; u.f = v; return (unsigned long)(u.i.m ^ (u.i.m >> 31)) + u.i.se * 131ul; }
static long double add(long double a, long double b) { return a + b; }
static long double scale(long double a, long double b) { return a * b; }
/* A long double between arguments that take every register, and after stack arguments of 8 bytes. */
static long double mixed(int i, long double a, double d, long double b, float f, u64 u) { return a * i + b / d - f + u; }
static long double many(long double a, int i1, int i2, int i3, int i4, int i5, int i6, int i7, long double b, double d1, double d2, double d3, double d4, double d5, double d6, double d7, double d8, double d9, long double c)
{
    return a + i1 + i2 * 2 + i3 * 3 + i4 * 4 + i5 * 5 + i6 * 6 + i7 * 7 + b * 8 + d1 + d2 * 2 + d3 * 3 + d4 * 4 + d5 * 5 + d6 * 6 + d7 * 7 + d8 * 8 + d9 * 9 + c * 10;
}
static long double sum(int n, ...)
{
    va_list ap;
    __builtin_va_start(ap, n);
    long double s = 0;
    for (int i = 0; i < n; i += 1)
    {
        if (i % 3 == 0) s += __builtin_va_arg(ap, long double) * (i + 1);
        else if (i % 3 == 1) s += __builtin_va_arg(ap, int);
        else s += __builtin_va_arg(ap, double);
    }
    __builtin_va_end(ap);
    return s;
}
static struct pair twice(struct pair p) { p.x = p.x * 2 + p.a; return p; }
static long double factorial(int n) { return n <= 1 ? 1.0L : n * factorial(n - 1); }
static double narrow(long double v) { return v; }
static long takes_int(int v, unsigned char c, _Bool b) { return v * 100 + c * 10 + b; }
static double takes_double(double d, float f) { return d * 4 + f; }
static int whole(long double v) { return v; }
static long double wide(int v) { return v; }
static long double silent(long double v) { if (v > 100) return v; }
static void out(long double* r, long double v) { *r = v; }
static long double (*chosen)(long double, long double) = scale;
long run(long x)
{
    long double a = x, b = 0.75L;
    unsigned long r = bits(add(a, b));
    r = r * 31 + bits(add(scale(a, b), add(b, 1)));
    r = r * 31 + bits(mixed(3, a, 2.0, b, 0.25f, 18446744073709551615ull));
    r = r * 31 + bits(many(a, 2, 3, 4, 5, 6, 7, 8, b, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19.5L));
    r = r * 31 + bits(sum(7, a, 2, 3.5, b, 5, 6.5, 7.5L));
    r = r * 31 + bits(sum(1, 2.5L)) + bits(sum(4, 1.0L, (int)x, 0.5, a));
    /* Past the registers: the sixth int of these is 8 bytes of the stack, and the long double after it is aligned. */
    r = r * 31 + bits(sum(19, a, 1, 1.5, b, 2, 2.5, a, 3, 3.5, b, 4, 4.5, a, 5, 5.5, b, 6, 6.5, 0.125L));
    /* A long double for a parameter of another type. */
    r = r * 31 + (unsigned long)takes_int(a * 2.9L, a * 50.7L, a * 0.01L) + (unsigned long)(takes_double(a / 3, b / 7) * 1e9) * 3;
    struct pair p = { 7, a, 'q' };
    struct pair q = twice(p);
    r = r * 31 + bits(q.x) + (unsigned long)q.a * 3 + (unsigned long)q.c * 5;
    r = r * 31 + bits(factorial(20)) + bits(factorial((int)x));
    r = r * 31 + (unsigned long)(narrow(a / 3) * 1e6) + (unsigned long)whole(a * 2.9L) * 3 + bits(wide((int)x - 9)) * 5;
    r = r * 31 + bits(chosen(a, b)) + bits((x > 3 ? add : scale)(a, 3));
    r = r * 31 + bits(silent(a + 200)) + bits(add(1, 2)) * 3 + bits(add(x, 0.5)) * 5 + bits(add(x > 2, b)) * 7;
    long double kept;
    out(&kept, add(a, a));
    (void)add(a, b);
    (void)silent(1);
    return (long)(r * 31 + bits(kept));
}
