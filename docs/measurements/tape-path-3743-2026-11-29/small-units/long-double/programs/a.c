typedef unsigned long long u64;
union ld { long double f; struct { u64 m; unsigned short se; } i; };
static unsigned long bits(long double v) { union ld u; u.f = v; return (unsigned long)(u.i.m ^ (u.i.m >> 31)) + u.i.se * 131ul; }
static long double third = 1.0L / 3, tiny = 0x1p-16445L, huge = 1.18973149535723176502e+4932L, minus = -0.1L;
static const long double table[4] = { 1, 2.5, -3.25L, 1e-4940L };
static long double none = 0.0L / 0.0L, both = -(1.0L / 0.0L) + 1 / 0.0L;
long run(long x)
{
    long double a = x, b = 2.5L, c = 0.1L, z = 0, one = 1;
    unsigned long r = bits(a + b);
    r = r * 31 + bits(a - b);
    r = r * 31 + bits(b - a);
    r = r * 31 + bits(a * c);
    r = r * 31 + bits(a / b);
    r = r * 31 + bits(b / a);
    r = r * 31 + bits(-a) + bits(+a) * 3;
    r = r * 31 + bits(z) + bits(one) * 3 + bits(-z) * 5;           /* a zero, a one, a negative zero */
    r = r * 31 + bits(-0.0L) + bits(a * -0.0L) * 3 + bits(0.0L) * 5 + bits(a + 1.0L) * 7 + bits(a * 2.0L) * 11;   /* and as constants */
    r = r * 31 + bits(__builtin_infl()) + bits(__builtin_nanl("")) * 3 + bits(__builtin_huge_vall()) * 5 + bits(-__builtin_infl()) * 7;
    r = r * 31 + bits(third) + bits(tiny) * 3 + bits(huge) * 5 + bits(minus) * 7;
    r = r * 31 + bits(table[x & 3]) + bits(table[(x + 1) & 3] * table[(x + 2) & 3]) * 3;
    r = r * 31 + bits(1.0L / 3 - a) + bits(a * 0x1.8p0L) * 3 + bits(a + 1e4000L) * 5 + bits(c * 3.14159265358979323846264338327950288L) * 7;
    r = r * 31 + bits((a + b) * (a - c) / (b + c) - a * b * c);
    r = r * 31 + bits(none) + bits(both) * 3 + bits(0.0L / 0.0L) * 5 + bits(a - a / z) * 7;   /* folded NaNs, an infinity made here */
    a += 1; b -= a; c *= b; one /= a;
    r = r * 31 + bits(a) + bits(b) * 3 + bits(c) * 5 + bits(one) * 7;
    return (long)r;
}
