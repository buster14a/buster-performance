#include <stdio.h>
#include <stdarg.h>
#include <string.h>

typedef unsigned long long u64;
typedef long long i64;

static void show(const char* what, long double x)
{
    unsigned char b[16];
    memset(b, 0, 16);
    memcpy(b, &x, 10);
    printf("%s:", what);
    for (int i = 9; i >= 0; i--) printf("%02x", b[i]);
    printf("\n");
}

long double g1 = 1.5L;
static const long double g2 = -0.1L, g3 = 1/3.0L, g4 = 0x1p-16445L, g5 = 1.18973149535723176502e+4932L;
long double garr[3] = { 1, 2.5, -3.25L };
struct S { int a; long double x; char c; } gs = { 7, 2.75L, 'q' };
union U { long double f; struct { u64 m; unsigned short se; } i; };
static const long double toint = 1/1.0842021724855044340e-19L;

long double add(long double a, long double b) { return a + b; }
long double sub(long double a, long double b) { return a - b; }
long double mul(long double a, long double b) { return a * b; }
long double div_(long double a, long double b) { return a / b; }
long double neg(long double a) { return -a; }
int lt(long double a, long double b) { return a < b; }
int le(long double a, long double b) { return a <= b; }
int gt(long double a, long double b) { return a > b; }
int ge(long double a, long double b) { return a >= b; }
int eq(long double a, long double b) { return a == b; }
int ne(long double a, long double b) { return a != b; }
int truth(long double a) { return a ? 1 : 0; }
int nott(long double a) { return !a; }
int andd(long double a, long double b) { return a && b; }
int orr(long double a, long double b) { return a || b; }

long double from_i(int x) { return x; }
long double from_u(unsigned x) { return x; }
long double from_l(i64 x) { return x; }
long double from_ul(u64 x) { return x; }
long double from_f(float x) { return x; }
long double from_d(double x) { return x; }
long double from_c(signed char x) { return x; }
long double from_uc(unsigned char x) { return x; }
long double from_s(short x) { return x; }
long double from_us(unsigned short x) { return x; }
long double from_b(_Bool x) { return x; }
int to_i(long double x) { return (int)x; }
unsigned to_u(long double x) { return (unsigned)x; }
i64 to_l(long double x) { return (i64)x; }
u64 to_ul(long double x) { return (u64)x; }
float to_f(long double x) { return (float)x; }
double to_d(long double x) { return (double)x; }
signed char to_c(long double x) { return (signed char)x; }
unsigned short to_us(long double x) { return (unsigned short)x; }
_Bool to_b(long double x) { return (_Bool)x; }

long double mixed(int i, long double a, double d, long double b, float f, u64 u)
{
    return a * i + b / d - f + u;
}

long double many(long double a, int i1, int i2, int i3, int i4, int i5, int i6, int i7, long double b, double d1, double d2, double d3, double d4, double d5, double d6, double d7, double d8, double d9, long double c)
{
    return a + i1 + i2 + i3 + i4 + i5 + i6 + i7 + b + d1 + d2 + d3 + d4 + d5 + d6 + d7 + d8 + d9 + c;
}

long double vsum(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    long double s = 0;
    for (int i = 0; i < n; i++)
    {
        if (i % 3 == 0) s += va_arg(ap, long double);
        else if (i % 3 == 1) s += va_arg(ap, int);
        else s += va_arg(ap, double);
    }
    va_end(ap);
    return s;
}

long double pick(int c, long double a, long double b) { return c ? a : b; }
long double pick2(int c, long double a) { return c ? a : 2; }
long double incs(long double* p) { long double a = (*p)++; long double b = ++*p; long double c = (*p)--; long double d = --*p; return a + 10 * b + 100 * c + 1000 * d; }
long double compound(long double x, int i, double d)
{
    x += i; x *= d; x -= 0.5L; x /= 3;
    i += x;
    d *= x;
    return x + i + d;
}
long double through(long double* p, int i) { p[i] += 1; p[i] *= p[i - 1]; return p[i]; }
long double fact(int n) { long double r = 1; while (n > 1) { r *= n; n--; } return r; }
long double loop(void) { long double s = 0; for (long double x = 0; x < 10; x += 0.25L) s += x * x; return s; }
struct S byvalue(struct S s) { s.x = s.x * 2 + s.a; return s; }
long double un(union U u) { u.i.se ^= 0x8000; return u.f; }
long double (*fp)(long double, long double) = add;

int main(void)
{
    show("g1", g1); show("g2", g2); show("g3", g3); show("g4", g4); show("g5", g5); show("toint", toint);
    show("garr0", garr[0]); show("garr1", garr[1]); show("garr2", garr[2]); show("gs", gs.x);
    show("add", add(1.25L, 2.5L)); show("sub", sub(1.25L, 2.5L)); show("mul", mul(1.1L, 3.3L)); show("div", div_(1, 3)); show("neg", neg(g3));
    long double nan = 0.0L / (g1 - 1.5L);
    printf("cmp %d%d%d%d%d%d %d%d%d%d%d%d %d%d%d%d%d%d\n", lt(1, 2), le(1, 2), gt(1, 2), ge(1, 2), eq(1, 2), ne(1, 2), lt(2, 2), le(2, 2), gt(2, 2), ge(2, 2), eq(2, 2), ne(2, 2),
           lt(nan, 2), le(nan, 2), gt(nan, 2), ge(nan, 2), eq(nan, nan), ne(nan, nan));
    printf("truth %d%d%d %d%d%d %d%d%d%d %d%d%d%d\n", truth(0), truth(-0.0L), truth(nan), nott(0), nott(3), nott(nan), andd(0, 1), andd(1, 0), andd(1, 1), andd(nan, 1), orr(0, 0), orr(0, 1), orr(1, 0), orr(nan, 0));
    show("from_i", from_i(-7)); show("from_u", from_u(4000000000u)); show("from_l", from_l(-1234567890123456789LL)); show("from_ul", from_ul(18446744073709551615ULL));
    show("from_ul2", from_ul(9223372036854775808ULL)); show("from_ul3", from_ul(123)); show("from_f", from_f(1.1f)); show("from_d", from_d(1.1));
    show("from_c", from_c(-5)); show("from_uc", from_uc(250)); show("from_s", from_s(-30000)); show("from_us", from_us(60000)); show("from_b", from_b(1));
    printf("to %d %d %u %lld %lld %llu %llu %llu %a %a %d %u %d %d\n", to_i(-7.9L), to_i(7.9L), to_u(4000000000.5L), to_l(-1234567890123456789.0L), to_l(9.99L), to_ul(18446744073709551615.0L), to_ul(9223372036854775808.0L), to_ul(123.9L),
           (double)to_f(1.1L), to_d(1.1L), to_c(-5.5L), to_us(60000.7L), to_b(0.1L), to_b(0));
    show("mixed", mixed(3, 1.5L, 2.0, 7.0L, 0.25f, 18446744073709551615ULL));
    show("many", many(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19));
    show("vsum", vsum(7, 1.5L, 2, 3.5, 4.5L, 5, 6.5, 7.5L));
    show("pick", pick(1, 1.5L, 2.5L)); show("pick", pick(0, 1.5L, 2.5L)); show("pick2", pick2(0, 9)); show("pick2", pick2(1, 9));
    long double v = 5; show("incs", incs(&v)); show("v", v);
    show("compound", compound(1.5L, 3, 2.5));
    long double arr[3] = { 2, 3, 4 }; show("through", through(arr, 1)); show("through", through(arr, 2));
    show("fact", fact(25)); show("loop", loop());
    struct S s = byvalue(gs); show("byvalue", s.x); printf("s %d %c\n", s.a, s.c);
    union U u; u.f = 1.5L; show("un", un(u));
    show("fp", fp(1, 2)); show("fp2", (*fp)(g1, g2));
    long double l = 1.0L; l = l + 1; show("l", l); l = -l; show("l", l); l = +l; show("l", l);
    int i = 3; i *= 1.5L; printf("i %d\n", i);
    double d = 1.0; d += 0.5L; printf("d %a\n", d);
    printf("sz %d %d %d\n", (int)sizeof(long double), (int)_Alignof(long double), (int)sizeof(1.0L + 1));
    printf("%Lg %Lg %La\n", g1, 1.0L / 3, 2.5L);
    char buf[64]; snprintf(buf, sizeof buf, "%.20Lf", 1.0L / 3); puts(buf);
    return 0;
}
