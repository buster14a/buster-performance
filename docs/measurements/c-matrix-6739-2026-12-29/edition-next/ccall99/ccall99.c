// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Standalone C99 function-call controls, one per -DBUSTER_CASE=1..16.
#include <stdarg.h>

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to a value from 1 to 16"
#elif BUSTER_CASE == 1
static int check_int_promotions(int tag, ...)
{
    va_list ap;
    int a, b, c, d;
    va_start(ap, tag);
    a = va_arg(ap, int); b = va_arg(ap, int); c = va_arg(ap, int); d = va_arg(ap, int);
    va_end(ap);
    return tag != 4 || a != -3 || b != 250 || c != 60000 || d != 1;
}
int main(void) { signed char c = -3; unsigned char uc = 250; unsigned short us = 60000; _Bool b = 1; return check_int_promotions(4, c, uc, us, b); }
#elif BUSTER_CASE == 2
static int check_float_promotions(int tag, ...)
{
    va_list ap;
    double a, b;
    va_start(ap, tag);
    a = va_arg(ap, double); b = va_arg(ap, double);
    va_end(ap);
    return tag != 2 || a != 0.5 || b != 1.25;
}
int main(void) { float a = 0.5f; float b = 1.25f; return check_float_promotions(2, a, b); }
#elif BUSTER_CASE == 3
static int check_mixed_varargs(int tag, ...)
{
    va_list ap;
    int a; double x; const long *p; long long l; long double ld;
    va_start(ap, tag);
    a = va_arg(ap, int); x = va_arg(ap, double); p = va_arg(ap, const long *); l = va_arg(ap, long long); ld = va_arg(ap, long double);
    va_end(ap);
    return tag != 7 || a != 2 || x != 0.5 || *p != 4L || l != 4294967297LL || ld != 1.25L;
}
int main(void) { const long v = 4L; return check_mixed_varargs(7, 2, 0.5, &v, 4294967297LL, 1.25L); }
#elif BUSTER_CASE == 4
static double old_mix(a, b)
    int a;
    double b;
{
    return a + b;
}
int main(void) { return old_mix(2, 0.5f) != 2.5; }
#elif BUSTER_CASE == 5
static int old_decl();
int main(void)
{
    return old_decl(4, 3.5f) != 7;
}
static int old_decl(int a, double b)
{
    return a + (int)b;
}
#elif BUSTER_CASE == 6
static double mix_proto(int a, float b, long c, double d)
{
    return (double)a + b + (double)c + d;
}
int main(void)
{
    long n = 4294967297L;
    return mix_proto(1, 0.5f, n, 2.25) != 4294967300.75;
}
#elif BUSTER_CASE == 7
static double many_mixed(int a, double x, int b, double y, int c, double z, int d, double w, int e, double u, int f, double v, int g, double s, int h, double t, double q)
{
    return a + b + c + d + e + f + g + h + x + y + z + w + u + v + s + t + q;
}
int main(void)
{
    double result = many_mixed(1, 0.5, 2, 0.5, 3, 0.5, 4, 0.5, 5, 0.5, 6, 0.5, 7, 0.5, 8, 0.5, 9.5);
    return result != 49.5;
}
#elif BUSTER_CASE == 8
static double bump(double x) { return x + 0.5; }
static double pair(int a, double x) { return a + 2.0 * x; }
int main(void)
{
    return pair(1, bump(pair(2, bump(0.25)))) != 9.0;
}
#elif BUSTER_CASE == 9
static int update(int *a, const int *b)
{
    int old = *a;
    *a = *b + 2;
    return old + *a;
}
int main(void) { int x = 5; const int y = 4; return !(update(&x, &y) == 11 && x == 6 && y == 4); }
#elif BUSTER_CASE == 10
static int advance_ptr(int **pp)
{
    int *q = *pp;
    *pp = q + 1;
    return **pp;
}
int main(void) { int values[3] = { 4, 7, 9 }; int *p = values; return !(advance_ptr(&p) == 7 && *p == 7 && p == values + 1); }
#elif BUSTER_CASE == 11
static int inc(int x) { return x + 1; }
static int apply(int x, int (*fn)(int)) { return fn(x); }
int main(void)
{
    int result = apply(4, inc);
    return result != 5;
}
#elif BUSTER_CASE == 12
struct Pair { int a; long b; };
static long sum_pair(struct Pair p)
{
    long total = p.a + p.b;
    p.a = 0;
    return total;
}
int main(void) { struct Pair p = { 7, 35 }; return !(sum_pair(p) == 42 && p.a == 7 && p.b == 35); }
#elif BUSTER_CASE == 13
struct Mix { double d; long x; };
static struct Mix scale(struct Mix m) { m.d *= 2.0; m.x += 3L; return m; }
int main(void)
{
    struct Mix m = { 1.5, 4L };
    struct Mix r = scale(m);
    return !(r.d == 3.0 && r.x == 7L && m.d == 1.5 && m.x == 4L);
}
#elif BUSTER_CASE == 14
static int digits(int a[static 3])
{
    return a[0] * 100 + a[1] * 10 + a[2];
}
int main(void)
{
    int a[3] = { 4, 5, 6 };
    return digits(a) != 456;
}
#elif BUSTER_CASE == 15
static int copy3(int dst[restrict 3], const int src[restrict 3])
{
    for (int i = 0; i < 3; i += 1) { dst[i] = src[i] + 1; }
    return dst[0] + dst[1] + dst[2];
}
int main(void)
{
    int s[3] = { 1, 2, 3 }, d[3] = { 0, 0, 0 };
    return !(copy3(d, s) == 9 && d[0] == 2 && d[1] == 3 && d[2] == 4 && s[0] == 1);
}
#elif BUSTER_CASE == 16
static int edges(int a[const static 3])
{
    return a[0] + a[2];
}
int main(void)
{
    int a[3] = { 5, 0, 7 };
    return edges(a) != 12;
}
#else
#error "BUSTER_CASE must be from 1 to 16"
#endif
