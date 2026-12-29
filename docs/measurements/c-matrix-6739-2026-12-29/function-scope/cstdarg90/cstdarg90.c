/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* ISO C90 <stdarg.h> controls selected with -DBUSTER_CASE=1..16. */

#include <stdarg.h>

#if BUSTER_CASE == 1
static int f(int count, ...)
{
    va_list ap; int v; va_start(ap, count); v = va_arg(ap, int); va_end(ap);
    return count == 1 && v == -123456;
}
int main(void)
{
    return f(1, -123456) != 1;
}
#elif BUSTER_CASE == 2
static int f(int count, ...)
{
    va_list ap; int i; int sum; va_start(ap, count); sum = 0;
    for (i = 0; i < count; ++i) { sum += va_arg(ap, int); }
    va_end(ap); return sum;
}
int main(void)
{
    return f(3, -4, 10, 11) != 17;
}
#elif BUSTER_CASE == 3
static int f(int count, ...)
{
    va_list ap; double d; va_start(ap, count); d = va_arg(ap, double); va_end(ap);
    return count == 1 && d == 1.25;
}
int main(void)
{
    return f(1, (float)1.25) != 1;
}
#elif BUSTER_CASE == 4
static int f(int count, ...)
{
    va_list ap; int a; double x; double y; va_start(ap, count); a = va_arg(ap, int); x = va_arg(ap, double); y = va_arg(ap, double); va_end(ap);
    return count == 3 && a == 7 && x == 0.5 && y == -2.25;
}
int main(void)
{
    return f(3, 7, (float)0.5, (float)-2.25) != 1;
}
#elif BUSTER_CASE == 5
static int f(int count, ...)
{
    va_list ap; int a; int b; int c; int d; int e;
    va_start(ap, count); a = va_arg(ap, int); b = va_arg(ap, int); c = va_arg(ap, int);
    d = va_arg(ap, int); e = va_arg(ap, int); va_end(ap); return a + b + c + d + e;
}
int main(void)
{
    return f(5, (signed char)-3, (unsigned char)250, (short)-30000, (unsigned short)60000, (char)65) != 30312;
}
#elif BUSTER_CASE == 6
static int f(int count, ...)
{
    va_list ap; unsigned int a; unsigned long b; long c; int ok;
    va_start(ap, count); a = va_arg(ap, unsigned int); b = va_arg(ap, unsigned long); c = va_arg(ap, long);
    ok = count == 3 && a == 4000000000u && b == 5000000000UL && c == -9000000000L; va_end(ap); return ok;
}
int main(void)
{
    return f(3, 4000000000u, 5000000000UL, -9000000000L) != 1;
}
#elif BUSTER_CASE == 7
static int f(int count, ...)
{
    va_list ap; int* p; void* v; char* s; int ok;
    va_start(ap, count); p = va_arg(ap, int*); v = va_arg(ap, void*); s = va_arg(ap, char*);
    ok = count == 3 && *p == 41 && v == (void *)p && *s == 'A'; va_end(ap); return ok;
}
int main(void)
{
    int x = 41; char c = 'A'; return f(3, &x, (void *)&x, &c) != 1;
}
#elif BUSTER_CASE == 8
struct S { int x; int y; };
static int f(int count, ...)
{
    va_list ap; struct S s; int ok; va_start(ap, count); s = va_arg(ap, struct S); ok = count == 1 && s.x == 3 && s.y == 9; va_end(ap);
    return ok;
}
int main(void)
{
    struct S s; s.x = 3; s.y = 9; return f(1, s) != 1;
}
#elif BUSTER_CASE == 9
struct M { double d; int i; };
static int f(int count, ...)
{
    va_list ap; struct M m; int ok; va_start(ap, count); m = va_arg(ap, struct M); ok = count == 1 && m.d == 2.5 && m.i == 7; va_end(ap);
    return ok;
}
int main(void)
{
    struct M m; m.d = 2.5; m.i = 7; return f(1, m) != 1;
}
#elif BUSTER_CASE == 10
struct B { long a; long b; long c; };
static int f(int count, ...)
{
    va_list ap; struct B b; int ok; va_start(ap, count); b = va_arg(ap, struct B); ok = count == 1 && b.a == 3 && b.b == 8 && b.c == 9; va_end(ap);
    return ok;
}
int main(void)
{
    struct B b; b.a = 3; b.b = 8; b.c = 9; return f(1, b) != 1;
}
#elif BUSTER_CASE == 11
union U { long l; double d; };
static int f(int count, ...)
{
    va_list ap; union U u; int ok; va_start(ap, count); u = va_arg(ap, union U); ok = count == 1 && u.d == 2.5; va_end(ap);
    return ok;
}
int main(void)
{
    union U u; u.d = 2.5; return f(1, u) != 1;
}
#elif BUSTER_CASE == 12
static int f(int count, ...)
{
    va_list ap; va_start(ap, count); va_end(ap);
    return count;
}
int main(void)
{
    return f(0) != 0;
}
#elif BUSTER_CASE == 13
static int f(int count, ...)
{
    va_list ap; int i; int sum; va_start(ap, count); sum = 0;
    for (i = 0; i < count; ++i) { sum += va_arg(ap, int); }
    va_end(ap); return sum;
}
int main(void)
{
    return f(0) != 0 || f(2, 4, 5) != 9 || f(3, -1, 2, 7) != 8;
}
#elif BUSTER_CASE == 14
static int f(int count, ...)
{
    va_list ap; int a; int b;
    va_start(ap, count); a = va_arg(ap, int); va_end(ap); va_start(ap, count); b = va_arg(ap, int); va_end(ap);
    return count == 1 && a == 23 && b == 23;
}
int main(void)
{
    return f(1, 23) != 1;
}
#elif BUSTER_CASE == 15
static int f(int count, ...)
{
    va_list ap; int i; int isum; double dsum; va_start(ap, count); isum = 0; dsum = 0.0;
    for (i = 0; i < count - 9; ++i) { isum += va_arg(ap, int); } for (i = 0; i < 9; ++i) { dsum += va_arg(ap, double); }
    va_end(ap); return count == 16 ? isum + (int)dsum : -1;
}
int main(void)
{
    float x; x = (float)1.5; return f(16, (char)1, (short)2, 3, (unsigned char)4, (unsigned short)5, 6, 7, x, x, x, x, x, x, x, x, x) != 41;
}
#elif BUSTER_CASE == 16
struct P { int a; int b; };
static int f(int count, ...)
{
    va_list ap; struct P p; int* q; double d; int ok; va_start(ap, count); p = va_arg(ap, struct P); q = va_arg(ap, int*); d = va_arg(ap, double);
    ok = count == 3 && p.a + p.b + *q == 9 && d == 2.5; va_end(ap); return ok;
}
int main(void)
{
    struct P p; int x; p.a = 2; p.b = 3; x = 4; return f(3, p, &x, (float)2.5) != 1;
}
#else
#error BUSTER_CASE must be 1..16
#endif
