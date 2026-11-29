// t2.c: the generator's own test of calls, records, floating values, variadic functions, bit-fields, switches,
// conditions with side effects, initializers and 128-bit products; its output is compared with clang's.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

typedef struct { int a; int b; } Pair;                 // in one register
typedef struct { long a; double b; } Mixed;            // a general and a vector register
typedef struct { double x; double y; } Point;          // two vector registers
typedef struct { long a; long b; long c; } Big;        // in memory
typedef struct { char c; short s; int i; long l; float f; double d; } Layout;
typedef struct { unsigned a : 3; unsigned b : 5; int c : 7; unsigned d : 17; } Bits;
typedef union { unsigned u; float f; unsigned char bytes[4]; } Pun;
enum Color { RED, GREEN = 5, BLUE };

static int counter;
static int bump(int by) { counter += by; return counter; }

static long many(int a, long b, short c, char d, unsigned e, long f, int g, long h, char i, double x, float y)
{
    return a + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + g * 7 + h * 8 + i * 9 + (long)(x * 10) + (long)(y * 11);
}
static Pair make_pair(int a, int b) { Pair p = { a, b }; return p; }
static Mixed make_mixed(long a, double b) { Mixed m; m.a = a; m.b = b; return m; }
static Point add_points(Point p, Point q) { Point r = { p.x + q.x, p.y + q.y }; return r; }
static Big make_big(long a) { Big b = { a, a * 2, a * 3 }; return b; }
static long sum_big(Big b, Pair p, Mixed m, Point q) { return b.a + b.b + b.c + p.a + p.b + m.a + (long)m.b + (long)(q.x + q.y); }
static long after_six(long a, long b, long c, long d, long e, long f, Big g, Pair h, long i) { return a + b + c + d + e + f + g.c + h.b + i; }

static double sum_va(const char* kinds, ...)
{
    va_list ap;
    va_start(ap, kinds);
    double total = 0;
    for (const char* k = kinds; *k; k++)
    {
        switch (*k)
        {
            case 'i': total += va_arg(ap, int); break;
            case 'l': total += (double)va_arg(ap, long); break;
            case 'd': total += va_arg(ap, double); break;
            case 's': total += (double)strlen(va_arg(ap, const char*)); break;
            case 'u': total += va_arg(ap, unsigned); break;
            default: break;
        }
    }
    va_end(ap);
    return total;
}

static int classify(int v)
{
    switch (v)
    {
        case 0: return 10;
        case 1: return 11;
        case 2: v += 1;
        case 3: return 13 + v;
        case 4: return 14;
        case 5: return 15;
        case 6: return 16;
        case 100: return 1;
        case -7: return 2;
        case 100000: return 3;
        default: return -1;
    }
}

static const char* names[] = { "zero", "one", "two", [5] = "five" };
static int table[4][3] = { { 1, 2, 3 }, { 4 }, [3] = { [2] = 9 } };
static Layout layout = { 'x', -2, 3, 4000000000L, 1.5f, 2.25 };
static const Layout* const layout_address = &layout;
static int* table_cell = &table[1][0];
static char text[] = "text";
static char padded[8] = "ab";
static int (*function)(int) = classify;
static double doubles[] = { 1, 2.5, -3e2, 0x1p-2 };
static unsigned char bytes[] = { 255, 256 - 1, 'a', '\n', 0 };
static long fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }

static void arithmetic(void)
{
    volatile int i = -17;
    volatile unsigned u = 4000000000u;
    volatile long l = -9000000000L;
    volatile unsigned long ul = 18000000000000000000ul;
    volatile short s = -300;
    volatile unsigned char c = 200;
    volatile signed char sc = -100;
    printf("div %d %d %u %u %ld %ld %lu %lu\n", i / 5, i % 5, u / 7, u % 7, l / 7, l % 7, ul / 9, ul % 9);
    printf("shift %d %d %u %ld %lu %d\n", i << 3, i >> 2, u >> 5, l >> 7, ul >> 60, 1 << (c & 7));
    printf("compare %d %d %d %d %d %d\n", i < 0, u > 3000000000u, l < i, ul > (unsigned long)l, s < sc, c > sc);
    printf("mixed %ld %lu %d %u\n", i + l, u + ul, s * sc, c * u);
    printf("narrow %d %d %d %d\n", (char)(c + 100), (short)(u), (unsigned char)(i), (signed char)(s));
    printf("bits %d %u %d %lx\n", i & 0xff, u | 15, i ^ -1, ~ul);
    printf("neg %d %ld %u %d\n", -i, -l, -u, !i);
    int x = 5;
    x += x++ * 2;
    x <<= 2;
    x %= 7;
    x ^= 0x55;
    printf("compound %d\n", x);
    long product = (long)i * l;
    unsigned __int128 wide = (unsigned __int128)ul * ul;
    printf("wide %ld %lx %lx\n", product, (unsigned long)(wide >> 64), (unsigned long)wide);
    __int128 signed_wide = (__int128)l * l;
    printf("signed wide %lx %lx\n", (unsigned long)(signed_wide >> 64), (unsigned long)signed_wide);
}

static void floating(void)
{
    volatile double d = 2.75;
    volatile float f = -1.25f;
    volatile int i = 7;
    volatile unsigned u = 4000000000u;
    volatile long l = -9000000000L;
    volatile unsigned long ul = 18000000000000000000ul;
    printf("float %g %g %g %g %g\n", d + f, d * f, d / f, d - i, f * i);
    printf("convert %d %ld %u %lu %g %g %g %g\n", (int)d, (long)(d * 1e10), (unsigned)(d * 1e9), (unsigned long)(d * 1e18), (double)i, (double)u, (double)l, (double)ul);
    printf("float compare %d %d %d %d %d\n", d > f, f < 0, d == 2.75, d != d, !f);
    printf("float narrow %g %g %g\n", (float)d, (double)(float)0.1, (double)(f + 0.1f));
    double nan = __builtin_nan("");
    printf("nan %d %d %d %d\n", nan == nan, nan != nan, nan < 1, !(nan >= 1));
    float fs[3] = { 1.5f, 2.5f };
    fs[2] = fs[0] * fs[1];
    fs[0] += 1;
    fs[1]++;
    printf("float array %g %g %g\n", fs[0], fs[1], fs[2]);
    printf("ternary %g %g\n", i > 3 ? d : f, i < 3 ? 1 : 2.5);
}

static void conditions(void)
{
    counter = 0;
    int a = bump(1) && bump(0) == 99 && bump(100);
    int b = bump(0) > 100 || bump(10) || bump(1000);
    int c = (bump(1), bump(2), counter > 13) ? bump(5) : bump(50);
    printf("conditions %d %d %d %d\n", a, b, c, counter);
    int n = 0;
    for (int i = 0; i < 20; i++)
    {
        if (i % 3 == 0) continue;
        if (i > 15) break;
        n += i & 1 ? i : -i;
    }
    int w = 10;
    while (w-- > 3) n += w;
    do { n ^= w; } while (++w < 2);
    printf("loops %d %d\n", n, w);
    int g = 0;
again:
    g++;
    if (g < 5) goto again;
    const char* p = "hello";
    int length = 0;
    while (*p++) length++;
    printf("goto %d %d\n", g, length);
    int deep = a ? (b ? (c > 3 ? 1 : 2) : 3) : (b ? 4 : (c ? 5 : 6));
    printf("deep %d %d\n", deep, !a == !b || (a && !c));
}

static void records(void)
{
    Pair p = make_pair(3, 4);
    Mixed m = make_mixed(5, 6.5);
    Point q1 = { 1, 2 };
    Point q9 = { 9, 9 };
    Point q3 = { 3, 4 };
    Point q0 = { 0, 0 };
    Point q10 = { 10, 20 };
    Point q = add_points(q1.x > 0 ? add_points(make_pair(0, 0).a ? q9 : q1, q3) : q0, q10);
    Big b = make_big(7);
    printf("records %d %d %ld %g %g %g %ld %ld %ld\n", p.a, p.b, m.a, m.b, q.x, q.y, b.a, b.b, b.c);
    printf("sum %ld %ld\n", sum_big(b, p, m, q), after_six(1, 2, 3, 4, 5, 6, b, p, 100));
    Big copy = b;
    copy.b = -1;
    Big* pb = &copy;
    pb->c += pb->a;
    Big array[3] = { b, copy, { 1, 2, 3 } };
    array[2] = array[0];
    printf("copies %ld %ld %ld %ld %ld\n", copy.b, copy.c, array[1].c, array[2].b, b.b);
    Bits bits = { 5, 17, -3, 100000 };
    bits.a += 4;
    bits.b = bits.b * 2;
    bits.c--;
    bits.d ^= 0x1ffff;
    printf("bit-fields %u %u %d %u %zu\n", bits.a, bits.b, bits.c, bits.d, sizeof(bits));
    Pun pun;
    pun.f = 1.0f;
    printf("union %x %d %zu %zu\n", pun.u, pun.bytes[3], sizeof(Layout), __builtin_offsetof(Layout, d));
    Layout local = { .d = 1.5, .c = 'q', .l = -5 };
    local.s = (short)(local.c + local.l);
    printf("layout %c %d %d %ld %g %g %c %ld\n", local.c, local.s, local.i, local.l, local.f, local.d, layout_address->c, layout_address->l);
}

static void statics(void)
{
    static int calls;
    static int* remembered = &calls;
    calls++;
    *remembered += 10;
    printf("statics %d %s %s %s %d %d %d %d %s %s %zu\n", calls, names[1], names[5], names[3] ? "set" : "null", table[0][2], table[1][0], table[3][2], *table_cell, text, padded, sizeof(text));
    printf("function %d %d %d %d %d %d %d\n", function(2), function(3), function(-7), function(100000), function(7), (*function)(100), classify(4));
    printf("doubles %g %g %g %g %d %d %d\n", doubles[0], doubles[1], doubles[2], doubles[3], bytes[0], bytes[1], bytes[3]);
    printf("enum %d %d %d %zu\n", RED, GREEN, BLUE, sizeof(enum Color));
    printf("generic %d %d %d\n", _Generic(calls, int: 1, long: 2, default: 3), _Generic(doubles[0], int: 1, double: 2, default: 3), _Generic(names[0], const char*: 4, default: 5));
}

int main(void)
{
    printf("many %ld\n", many(1, 2, 3, 4, 5, 6, 7, 8, 9, 1.5, 2.5f));
    printf("variadic %g\n", sum_va("ildsuidd", 1, 2L, 3.5, "four", 5u, -6, 7.25, 1e3));
    printf("classify");
    for (int v = -8; v < 9; v++) printf(" %d", classify(v));
    printf(" %d %d\n", classify(100), classify(100000));
    printf("fib %ld\n", fib(20));
    arithmetic();
    floating();
    conditions();
    records();
    statics();
    statics();
    return 0;
}
