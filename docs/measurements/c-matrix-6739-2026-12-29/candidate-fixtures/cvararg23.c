// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 variadic functions with only ellipsis (cases 1-8) or named parameters and one-argument va_start (cases 9-16).
// Select one case with -DBUSTER_CASE=1..16; each returns 0 only when its runtime checks pass.
#include <stdarg.h>

#if BUSTER_CASE == 1
static int v(...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    va_end(cp); va_end(ap);
    return 0;
}
int main(void) { return v(); }
#elif BUSTER_CASE == 2
static int v(...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    int a = va_arg(ap, int); int b = va_arg(ap, int);
    int c = va_arg(ap, int); int d = va_arg(cp, int);
    va_end(cp); va_end(ap);
    return (a == -3 && b == 65000 && c == 1 && d == -3) ? 0 : 1;
}
int main(void) { return v((signed char)-3, (unsigned short)65000, (_Bool)1); }
#elif BUSTER_CASE == 3
static int v(...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    double a = va_arg(ap, double); double b = va_arg(ap, double);
    double c = va_arg(ap, double); double d = va_arg(cp, double);
    va_end(cp); va_end(ap);
    return (a == 1.5 && b == -0.25 && c == 2.75 && d == 1.5) ? 0 : 1;
}
int main(void) { return v(1.5f, -0.25, 2.75f); }
#elif BUSTER_CASE == 4
struct S { unsigned char a, b, c; };
static int v(...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    struct S s = va_arg(ap, struct S); struct S t = va_arg(cp, struct S);
    va_end(cp); va_end(ap);
    return (s.a == 1 && s.b == 2 && s.c == 253 && t.a == 1 && t.b == 2 && t.c == 253) ? 0 : 1;
}
int main(void) { return v((struct S){ 1, 2, 253 }); }
#elif BUSTER_CASE == 5
struct S { int a, b; };
static int v(...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    struct S s = va_arg(ap, struct S); int x = va_arg(ap, int); struct S t = va_arg(cp, struct S);
    va_end(cp); va_end(ap);
    return (s.a == 5 && s.b == -6 && x == 7 && t.a == 5 && t.b == -6) ? 0 : 1;
}
int main(void) { return v((struct S){ 5, -6 }, 7); }
#elif BUSTER_CASE == 6
struct S { float a, b; };
static int v(...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    struct S s = va_arg(ap, struct S); double d = va_arg(ap, double); struct S t = va_arg(cp, struct S);
    va_end(cp); va_end(ap);
    return (s.a == 1.25f && s.b == -2.5f && d == 3.75 && t.a == 1.25f && t.b == -2.5f) ? 0 : 1;
}
int main(void) { return v((struct S){ 1.25f, -2.5f }, 3.75f); }
#elif BUSTER_CASE == 7
struct S { int a, b, c; };
static int v(...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    struct S s = va_arg(ap, struct S); double d = va_arg(ap, double); struct S t = va_arg(cp, struct S);
    va_end(cp); va_end(ap);
    return (s.a == 11 && s.b == 22 && s.c == 33 && d == 0.5 && t.a == 11 && t.b == 22 && t.c == 33) ? 0 : 1;
}
int main(void) { return v((struct S){ 11, 22, 33 }, 0.5f); }
#elif BUSTER_CASE == 8
struct S { long a; double b; };
static int v(...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    struct S s = va_arg(ap, struct S); double d = va_arg(ap, double); long l = va_arg(ap, long); struct S t = va_arg(cp, struct S);
    va_end(cp); va_end(ap);
    return (s.a == 9 && s.b == 1.5 && d == -2.25 && l == 44 && t.a == 9 && t.b == 1.5) ? 0 : 1;
}
int main(void) { return v((struct S){ 9, 1.5 }, -2.25f, 44L); }
#elif BUSTER_CASE == 9
static int v(int n, ...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    va_end(cp); va_end(ap);
    return n == 7 ? 0 : 1;
}
int main(void) { return v(7); }
#elif BUSTER_CASE == 10
static int v(int tag, ...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    int a = va_arg(ap, int); int b = va_arg(ap, int); int c = va_arg(ap, int); int d = va_arg(cp, int);
    va_end(cp); va_end(ap);
    return (tag == 4 && a == 1 && b == 255 && c == -30000 && d == 1) ? 0 : 1;
}
int main(void) { return v(4, (_Bool)1, (unsigned char)255, (short)-30000); }
#elif BUSTER_CASE == 11
static int v(int a, long b, ...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    unsigned int u = va_arg(ap, unsigned int); long l = va_arg(ap, long);
    unsigned int uc = va_arg(cp, unsigned int);
    va_end(cp); va_end(ap);
    return (a == -1 && b == 1234567890123L && u == 4000000000u && l == -9000000000L && uc == 4000000000u) ? 0 : 1;
}
int main(void) { return v(-1, 1234567890123L, 4000000000u, -9000000000L); }
#elif BUSTER_CASE == 12
static int v(double base, int tag, ...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    double x = va_arg(ap, double); int y = va_arg(ap, int); double z = va_arg(cp, double);
    va_end(cp); va_end(ap);
    return (base == 1.25 && tag == 6 && x == -3.5 && y == 1 && z == -3.5) ? 0 : 1;
}
int main(void) { return v(1.25, 6, -3.5f, (_Bool)1); }
#elif BUSTER_CASE == 13
struct P { long a; double b; };
static int v(struct P p, ...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    int x = va_arg(ap, int); double d = va_arg(ap, double); int y = va_arg(cp, int);
    va_end(cp); va_end(ap);
    return (p.a == 3 && p.b == 0.5 && x == 4 && d == 2.25 && y == 4) ? 0 : 1;
}
int main(void) { return v((struct P){ 3, 0.5 }, 4, 2.25f); }
#elif BUSTER_CASE == 14
struct S { double a, b; };
static int v(struct S p, ...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    struct S q = va_arg(ap, struct S); double f = va_arg(ap, double); struct S r = va_arg(cp, struct S);
    va_end(cp); va_end(ap);
    return (p.a == 0.5 && p.b == -1.5 && q.a == 2.5 && q.b == 3.5 && f == 4.5 && r.a == 2.5 && r.b == 3.5) ? 0 : 1;
}
int main(void) { return v((struct S){ 0.5, -1.5 }, (struct S){ 2.5, 3.5 }, 4.5f); }
#elif BUSTER_CASE == 15
struct A { double a; long b; }; struct B { long a, b; };
static int v(int tag, ...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    struct A x = va_arg(ap, struct A); struct B y = va_arg(ap, struct B); struct A z = va_arg(cp, struct A);
    va_end(cp); va_end(ap);
    return (tag == 8 && x.a == 1.5 && x.b == 2 && y.a == 3 && y.b == 4 && z.a == 1.5 && z.b == 2) ? 0 : 1;
}
int main(void) { return v(8, (struct A){ 1.5, 2 }, (struct B){ 3, 4 }); }
#elif BUSTER_CASE == 16
static int v(int tag, ...)
{
    va_list ap, cp;
    va_start(ap); va_copy(cp, ap);
    int sum = 0; for (int i = 0; i < 6; ++i) sum += va_arg(ap, int); double d = va_arg(ap, double); int first = va_arg(cp, int);
    va_end(cp); va_end(ap);
    return (tag == 5 && sum == 75 && d == 2.5 && first == 10) ? 0 : 1;
}
int main(void) { return v(5, 10, 11, 12, 13, 14, 15, 2.5f); }
#else
#error "BUSTER_CASE must be an integer from 1 to 16"
#endif
