// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C17 variadic SysV AMD64 boundary controls; select one case with -DBUSTER_CASE=1..16.
#include <stdarg.h>

#if BUSTER_CASE == 1
static int probe(double tag, ...)
{
    va_list ap;
    va_start(ap, tag);
    int a = va_arg(ap, int);
    long b = va_arg(ap, long);
    int c = va_arg(ap, int);
    long d = va_arg(ap, long);
    int e = va_arg(ap, int);
    long f = va_arg(ap, long);
    double x = va_arg(ap, double);
    double y = va_arg(ap, double);
    long spill = va_arg(ap, long);
    va_end(ap);
    return tag == 0.5 && a == -7 && b == 2 && c == 3 && d == 4 && e == 5 && f == 6
        && x == 1.5 && y == 2.5 && spill == 9;
}
int main(void)
{
    int ok = probe(0.5, -7, 2L, 3, 4L, 5, 6L, 1.5, 2.5, 9L);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 2
static int probe(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    long a = va_arg(ap, long);
    long b = va_arg(ap, long);
    long *p = va_arg(ap, long *);
    long c = va_arg(ap, long);
    long d = va_arg(ap, long);
    long *q = va_arg(ap, long *);
    double x = va_arg(ap, double);
    double y = va_arg(ap, double);
    int z = va_arg(ap, int);
    va_end(ap);
    return n == 1 && a == 2 && b == 3 && c == 4 && d == 5
        && p != 0 && *p == 20 && q != 0 && *q == 30
        && x == 6.5 && y == 7.5 && z == 8;
}
int main(void)
{
    long v[3] = { 10, 20, 30 };
    int ok = probe(1, 2L, 3L, &v[1], 4L, 5L, &v[2], 6.5, 7.5, 8);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 3
static int probe(int tag, ...)
{
    va_list ap;
    va_start(ap, tag);
    int ok = tag == 9;
    for (int i = 0; i < 8; ++i)
    {
        double d = va_arg(ap, double);
        ok = ok && d == 1.5 + (double)i;
    }
    double sd = va_arg(ap, double);
    for (int j = 0; j < 5; ++j)
    {
        int v = va_arg(ap, int);
        ok = ok && v == j + 1;
    }
    int si = va_arg(ap, int);
    va_end(ap);
    return ok && sd == 10.5 && si == 99;
}
int main(void)
{
    int ok = probe(9, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5, 10.5, 1, 2, 3, 4, 5, 99);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 4
typedef struct { long x; long y; } Pair;
_Static_assert(sizeof(Pair) == 16u && _Alignof(Pair) == 8u, "Pair ABI");
static int probe(int a, ...)
{
    va_list ap;
    va_start(ap, a);
    long b = va_arg(ap, long);
    long c = va_arg(ap, long);
    long d = va_arg(ap, long);
    long e = va_arg(ap, long);
    Pair p = va_arg(ap, Pair);
    long tail = va_arg(ap, long);
    va_end(ap);
    return a == 1 && b == 2 && c == 3 && d == 4 && e == 5
        && p.x == 10 && p.y == 20 && tail == 6;
}
int main(void)
{
    Pair p = { 10L, 20L };
    int ok = probe(1, 2L, 3L, 4L, 5L, p, 6L);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 5
typedef struct { double x; double y; } DPair;
_Static_assert(sizeof(DPair) == 16u && _Alignof(DPair) == 8u, "DPair ABI");
static int probe(double a0, ...)
{
    va_list ap;
    va_start(ap, a0);
    int ok = a0 == 1.5;
    for (int i = 0; i < 6; ++i)
    {
        double v = va_arg(ap, double);
        ok = ok && v == 2.5 + (double)i;
    }
    DPair p = va_arg(ap, DPair);
    double last = va_arg(ap, double);
    double tail = va_arg(ap, double);
    va_end(ap);
    return ok && p.x == 8.5 && p.y == 9.5 && last == 10.5 && tail == 11.5;
}
int main(void)
{
    DPair p = { 8.5, 9.5 };
    int ok = probe(1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, p, 10.5, 11.5);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 6
typedef struct { long i; double d; } Mixed;
_Static_assert(sizeof(Mixed) == 16u && _Alignof(Mixed) == 8u, "Mixed ABI");
static int probe(long a, long b, long c, long d, long e, double x0, double x1,
    double x2, double x3, double x4, double x5, double x6, ...)
{
    va_list ap;
    va_start(ap, x6);
    Mixed m = va_arg(ap, Mixed);
    long tail = va_arg(ap, long);
    double last = va_arg(ap, double);
    va_end(ap);
    return a == 1 && b == 2 && c == 3 && d == 4 && e == 5
        && x0 == 0.5 && x1 == 1.5 && x2 == 2.5 && x3 == 3.5
        && x4 == 4.5 && x5 == 5.5 && x6 == 6.5
        && m.i == 44 && m.d == 7.5 && tail == 8 && last == 9.5;
}
int main(void)
{
    Mixed m = { 44L, 7.5 };
    int ok = probe(1L, 2L, 3L, 4L, 5L, 0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5,
        m, 8L, 9.5);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 7
typedef struct { float a; float b; } F2;
typedef struct { float a; float b; float c; } F3;
_Static_assert(sizeof(F2) == 8u && _Alignof(F2) == 4u, "F2 ABI");
_Static_assert(sizeof(F3) == 12u && _Alignof(F3) == 4u, "F3 ABI");
static int probe(int tag, ...)
{
    va_list ap;
    va_start(ap, tag);
    F2 p = va_arg(ap, F2);
    double d = va_arg(ap, double);
    F3 q = va_arg(ap, F3);
    int i = va_arg(ap, int);
    F2 r = va_arg(ap, F2);
    va_end(ap);
    return tag == 7 && p.a == 1.5f && p.b == 2.25f && d == 3.5
        && q.a == 4.5f && q.b == 5.75f && q.c == 6.25f && i == 8
        && r.a == 9.5f && r.b == 10.25f;
}
int main(void)
{
    F2 p = { 1.5f, 2.25f };
    F3 q = { 4.5f, 5.75f, 6.25f };
    F2 r = { 9.5f, 10.25f };
    int ok = probe(7, p, 3.5, q, 8, r);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 8
typedef struct { int a; int b; } P2;
typedef struct { P2 p; int c; } P3;
typedef struct { P3 q; int d; } P4;
_Static_assert(sizeof(P2) == 8u && sizeof(P3) == 12u && sizeof(P4) == 16u, "nested sizes");
_Static_assert(_Alignof(P2) == 4u && _Alignof(P3) == 4u && _Alignof(P4) == 4u, "nested align");
static int probe(double d0, ...)
{
    va_list ap;
    va_start(ap, d0);
    P4 r = va_arg(ap, P4);
    P3 s = va_arg(ap, P3);
    P2 t = va_arg(ap, P2);
    int tail = va_arg(ap, int);
    double d1 = va_arg(ap, double);
    long spill = va_arg(ap, long);
    va_end(ap);
    return d0 == 0.5 && r.q.p.a == 1 && r.q.p.b == 2 && r.q.c == 3 && r.d == 4
        && s.p.a == 5 && s.p.b == 6 && s.c == 7 && t.a == 8 && t.b == 9
        && tail == 10 && d1 == 1.5 && spill == 11;
}
int main(void)
{
    P4 r = { { { 1, 2 }, 3 }, 4 };
    P3 s = { { 5, 6 }, 7 };
    P2 t = { 8, 9 };
    int ok = probe(0.5, r, s, t, 10, 1.5, 11L);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 9
typedef struct { long a; double b; long c; } Big;
_Static_assert(sizeof(Big) == 24u && _Alignof(Big) == 8u, "Big ABI");
static int probe(long a, long b, long c, long d, long e, double x, ...)
{
    va_list ap;
    va_start(ap, x);
    Big big = va_arg(ap, Big);
    double y = va_arg(ap, double);
    long tail = va_arg(ap, long);
    long spill = va_arg(ap, long);
    va_end(ap);
    return a == 1 && b == 2 && c == 3 && d == 4 && e == 5 && x == 0.5
        && big.a == 10 && big.b == 11.5 && big.c == 12
        && y == 6.5 && tail == 60 && spill == 70;
}
int main(void)
{
    Big big = { 10L, 11.5, 12L };
    int ok = probe(1L, 2L, 3L, 4L, 5L, 0.5, big, 6.5, 60L, 70L);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 10
typedef struct { long double ld; long a; long b; } BigLD;
_Static_assert(sizeof(long double) == 16u && _Alignof(long double) == 16u, "long double ABI");
_Static_assert(sizeof(BigLD) == 32u && _Alignof(BigLD) == 16u, "BigLD ABI");
static int probe(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    long g1 = va_arg(ap, long);
    long g2 = va_arg(ap, long);
    long g3 = va_arg(ap, long);
    long g4 = va_arg(ap, long);
    long g5 = va_arg(ap, long);
    long s0 = va_arg(ap, long);
    long double ld = va_arg(ap, long double);
    BigLD bl = va_arg(ap, BigLD);
    double d = va_arg(ap, double);
    long s1 = va_arg(ap, long);
    va_end(ap);
    return n == 9 && g1 == 1 && g2 == 2 && g3 == 3 && g4 == 4 && g5 == 5
        && s0 == 6 && ld == 1.25L && bl.ld == 2.5L && bl.a == 42 && bl.b == 43
        && d == 5.5 && s1 == 7;
}
int main(void)
{
    BigLD bl = { 2.5L, 42L, 43L };
    int ok = probe(9, 1L, 2L, 3L, 4L, 5L, 6L, 1.25L, bl, 5.5, 7L);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 11
static int probe(long double base, double d0, ...)
{
    va_list ap;
    va_start(ap, d0);
    int ok = base == 1.25L && d0 == 0.5;
    for (int i = 0; i < 6; ++i)
    {
        long v = va_arg(ap, long);
        ok = ok && v == (long)(i + 1);
    }
    for (int j = 0; j < 7; ++j)
    {
        double v = va_arg(ap, double);
        ok = ok && v == 10.5 + (double)j;
    }
    double t = va_arg(ap, double);
    long u = va_arg(ap, long);
    va_end(ap);
    return ok && t == 20.5 && u == 99;
}
int main(void)
{
    int ok = probe(1.25L, 0.5, 1L, 2L, 3L, 4L, 5L, 6L,
        10.5, 11.5, 12.5, 13.5, 14.5, 15.5, 16.5, 20.5, 99L);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 12
_Static_assert(sizeof(signed char) == 1u && sizeof(short) == 2u && sizeof(int) == 4u, "small sizes");
_Static_assert(sizeof(float) == 4u && sizeof(double) == 8u && sizeof(long) == 8u, "LP64 sizes");
_Static_assert(sizeof(unsigned int) == 4u, "unsigned int size");
static int probe(int dummy, ...)
{
    va_list ap;
    va_start(ap, dummy);
    int sc = va_arg(ap, int);
    int uc = va_arg(ap, int);
    int sh = va_arg(ap, int);
    int us = va_arg(ap, int);
    int b = va_arg(ap, int);
    double f = va_arg(ap, double);
    double d = va_arg(ap, double);
    unsigned int ui = va_arg(ap, unsigned int);
    long l = va_arg(ap, long);
    va_end(ap);
    return dummy == 0 && sc == -5 && uc == 250 && sh == -30000 && us == 60000 && b == 1
        && f == 0.25 && d == -1.5 && ui == 4000000000u && l == -1234567890123L;
}
int main(void)
{
    signed char sc = -5;
    unsigned char uc = 250;
    short sh = -30000;
    unsigned short us = 60000;
    _Bool b = 1;
    float f = 0.25f;
    double d = -1.5;
    unsigned int ui = 4000000000u;
    long l = -1234567890123L;
    int ok = probe(0, sc, uc, sh, us, b, f, d, ui, l);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 13
typedef struct { char c; double d; } Pad;
typedef struct { double d; char c; } Pad2;
_Static_assert(sizeof(Pad) == 16u && _Alignof(Pad) == 8u, "Pad ABI");
_Static_assert(sizeof(Pad2) == 16u && _Alignof(Pad2) == 8u, "Pad2 ABI");
static int probe(int tag, double seed, ...)
{
    va_list ap;
    va_start(ap, seed);
    Pad2 q = va_arg(ap, Pad2);
    int ok = tag == 1 && seed == 0.5 && q.d == 8.5 && q.c == 'B';
    for (int i = 0; i < 6; ++i)
    {
        double v = va_arg(ap, double);
        ok = ok && v == 2.5 + (double)i;
    }
    Pad p = va_arg(ap, Pad);
    long tail = va_arg(ap, long);
    double last = va_arg(ap, double);
    va_end(ap);
    return ok && p.c == 'A' && p.d == 1.5 && tail == 9 && last == 10.5;
}
int main(void)
{
    Pad2 q = { 8.5, 'B' };
    Pad p = { 'A', 1.5 };
    int ok = probe(1, 0.5, q, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, p, 9L, 10.5);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 14
typedef struct { long x; long y; } Pair;
typedef struct { double x; double y; } DPair;
_Static_assert(sizeof(Pair) == 16u && _Alignof(Pair) == 8u, "Pair ABI");
_Static_assert(sizeof(DPair) == 16u && _Alignof(DPair) == 8u, "DPair ABI");
static int probe(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    Pair p = va_arg(ap, Pair);
    double x = va_arg(ap, double);
    va_list ap2;
    va_copy(ap2, ap);
    long a = va_arg(ap, long);
    long b = va_arg(ap, long);
    long c = va_arg(ap, long);
    double y = va_arg(ap, double);
    DPair q = va_arg(ap, DPair);
    long spill = va_arg(ap, long);
    double z = va_arg(ap, double);
    long a2 = va_arg(ap2, long);
    long b2 = va_arg(ap2, long);
    long c2 = va_arg(ap2, long);
    double y2 = va_arg(ap2, double);
    DPair q2 = va_arg(ap2, DPair);
    long spill2 = va_arg(ap2, long);
    double z2 = va_arg(ap2, double);
    va_end(ap);
    va_end(ap2);
    return n == 1 && p.x == 10 && p.y == 20 && x == 0.5
        && a == 1 && b == 2 && c == 3 && y == 1.5 && q.x == 30.5 && q.y == 40.5
        && spill == 4 && z == 2.5
        && a2 == 1 && b2 == 2 && c2 == 3 && y2 == 1.5 && q2.x == 30.5 && q2.y == 40.5
        && spill2 == 4 && z2 == 2.5;
}
int main(void)
{
    Pair p = { 10L, 20L };
    DPair q = { 30.5, 40.5 };
    int ok = probe(1, p, 0.5, 1L, 2L, 3L, 1.5, q, 4L, 2.5);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 15
typedef struct { int i; float f; } IF;
typedef struct { float f; int i; } FI;
_Static_assert(sizeof(IF) == 8u && _Alignof(IF) == 4u, "IF ABI");
_Static_assert(sizeof(FI) == 8u && _Alignof(FI) == 4u, "FI ABI");
static int probe(double d0, ...)
{
    va_list ap;
    va_start(ap, d0);
    IF a = va_arg(ap, IF);
    FI b = va_arg(ap, FI);
    long c = va_arg(ap, long);
    double x = va_arg(ap, double);
    long d = va_arg(ap, long);
    double y = va_arg(ap, double);
    long e = va_arg(ap, long);
    long f = va_arg(ap, long);
    long spill = va_arg(ap, long);
    va_end(ap);
    return d0 == 0.5 && a.i == -3 && a.f == 1.5f && b.f == 2.25f && b.i == 4
        && c == 5 && x == 3.5 && d == 6 && y == 4.5 && e == 7 && f == 8 && spill == 9;
}
_Static_assert(_Generic(&probe, int (*)(double, ...): 1, default: 0), "probe type");
int main(void)
{
    IF a = { -3, 1.5f };
    FI b = { 2.25f, 4 };
    int (*fp)(double, ...) = probe;
    int first = probe(0.5, a, b, 5L, 3.5, 6L, 4.5, 7L, 8L, 9L);
    int second = fp(0.5, a, b, 5L, 3.5, 6L, 4.5, 7L, 8L, 9L);
    return (first && second) ? 0 : 1;
}
#elif BUSTER_CASE == 16
_Static_assert(sizeof(long double) == 16u && _Alignof(long double) == 16u, "long double ABI");
static int probe(double a0, ...)
{
    va_list ap;
    va_start(ap, a0);
    int ok = a0 == 0.5;
    for (int i = 0; i < 7; ++i)
    {
        double v = va_arg(ap, double);
        ok = ok && v == 1.5 + (double)i;
    }
    long double ld = va_arg(ap, long double);
    long g0 = va_arg(ap, long);
    long g1 = va_arg(ap, long);
    long g2 = va_arg(ap, long);
    long g3 = va_arg(ap, long);
    long g4 = va_arg(ap, long);
    long g5 = va_arg(ap, long);
    double sd = va_arg(ap, double);
    long sl = va_arg(ap, long);
    va_end(ap);
    return ok && ld == 3.25L && g0 == 10 && g1 == 11 && g2 == 12 && g3 == 13
        && g4 == 14 && g5 == 15 && sd == 20.5 && sl == 30;
}
int main(void)
{
    int ok = probe(0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 3.25L,
        10L, 11L, 12L, 13L, 14L, 15L, 20.5, 30L);
    return ok ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
