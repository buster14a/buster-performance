typedef unsigned long long u64;
union ld { long double f; struct { u64 m; unsigned short se; } i; };
union d { double f; u64 u; };
union f { float f; unsigned u; };
static unsigned long bits(long double v) { union ld u; u.f = v; return (unsigned long)(u.i.m ^ (u.i.m >> 31)) + u.i.se * 131ul; }
static unsigned long dbits(double v) { union d u; u.f = v; return (unsigned long)u.u; }
static unsigned long fbits(float v) { union f u; u.f = v; return u.u; }
long run(long x)
{
    signed char c = (signed char)(x - 70);
    unsigned char uc = (unsigned char)(x + 200);
    short s = (short)(x - 30000);
    unsigned short us = (unsigned short)(x + 60000);
    int i = (int)x - 2000000000;
    unsigned u = (unsigned)x + 4000000000u;
    long l = x - 9000000000000000000L;
    u64 ul = (u64)x + 18000000000000000000ull;
    u64 low = (u64)x;
    float f = x * 0.37f;
    double d = x * 0.3701;
    _Bool t = x > 3;
    /* From objects of every arithmetic type, */
    unsigned long r = bits(c);
    r = r * 31 + bits(uc);
    r = r * 31 + bits(s);
    r = r * 31 + bits(us);
    r = r * 31 + bits(i);
    r = r * 31 + bits(u);
    r = r * 31 + bits(l);
    r = r * 31 + bits(ul);
    r = r * 31 + bits(low);
    r = r * 31 + bits(f);
    r = r * 31 + bits(d);
    r = r * 31 + bits(t);
    /* from values in registers, and from a condition. */
    r = r * 31 + bits(i + 1) + bits(u + 1u) * 3 + bits(l + 1) * 5 + bits(ul + 1) * 7 + bits(f + 1) * 11 + bits(d + 1) * 13 + bits(x > 5) * 17 + bits((short)(s + 1)) * 19 + bits(low * 3) * 23;
    /* To every arithmetic type: truncated toward zero, and past 2^63 for an unsigned one. */
    long double v = x * 1.37L - 3, w = -v, big = v * 4e18L, zero = 0, tiny = 0x1p-16445L;
    r = r * 31 + (unsigned long)(signed char)v + (unsigned long)(signed char)w * 3 + (unsigned long)(unsigned char)v * 5;
    r = r * 31 + (unsigned long)(short)(v * 1000) + (unsigned long)(short)(w * 1000) * 3 + (unsigned long)(unsigned short)(v * 9000) * 5;
    r = r * 31 + (unsigned long)(int)(v * 1e8L) + (unsigned long)(int)(w * 1e8L) * 3 + (unsigned long)(unsigned)(v * 9e8L) * 5;
    r = r * 31 + (unsigned long)(long)(v * 1e18L) + (unsigned long)(long)(w * 1e18L) * 3;
    r = r * 31 + ((u64)big >> 3) + (u64)v * 3 + ((u64)(big - v * 1e18L) >> 7) * 5 + ((u64)9223372036854775808.0L >> 9) * 7 + ((u64)18446744073709551615.0L >> 11) * 11;
    r = r * 31 + bits(18446744073709551615ull) + bits(9223372036854775808ull) * 3 + bits(v * 18446744073709551615ull) * 5 + bits(-1) * 7 + bits(4000000000u) * 11;
    r = r * 31 + fbits((float)(v / 3)) + dbits((double)(v / 3)) * 3 + fbits((float)1.1L) * 5 + dbits((double)1.1L) * 7;
    /* One rounding where two would differ; and a folded invalid operation's NaN is the positive one in every format. */
    r = r * 31 + fbits((float)0x1.000001000000001p0L) + (dbits(0.0 / 0.0) >> 13) * 3 + fbits(0.0f / 0.0f) * 5 + (dbits(-(0.0 / 0.0)) >> 17) * 7;
    r = r * 31 + (_Bool)v + (_Bool)zero * 2 + (_Bool)tiny * 4 + (_Bool)0.0L * 8 + (_Bool)0.1L * 16;
    int n = 3;
    n *= 1.5L;
    d += 0.5L;
    f -= v;
    c += 2.9L;
    r = r * 31 + (unsigned long)n + dbits(d) * 3 + fbits(f) * 5 + (unsigned long)c * 7;
    r = r * 31 + (unsigned long)(int)2.9L + (unsigned long)(int)-2.9L * 3 + (unsigned long)sizeof(long double) * 5 + (unsigned long)_Alignof(long double) * 7 + (unsigned long)sizeof(v + 1) * 11;
    return (long)r;
}
