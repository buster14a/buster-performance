/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* ISO C90 function-pointer controls; compile with -DBUSTER_CASE=1..16. */

#if BUSTER_CASE == 1
static int add(int x, int y) { return x + y; }
int main(void)
{
    int a = add(2, 3);
    int b = (&add)(4, 6);
    return (a == 5 && b == 10) ? 0 : 1;
}
#elif BUSTER_CASE == 2
static long scale(long x, int n) { return x * (long)n; }
int main(void)
{
    long (*fp)(long, int) = scale;
    long a = (*fp)(6L, 7);
    long b = fp(2L, 9);
    return (a == 42L && b == 18L) ? 0 : 1;
}
#elif BUSTER_CASE == 3
static int inc(int x) { return x + 1; }
int main(void)
{
    int (*fp)(int) = &inc;
    int (**pp)(int) = &fp;
    int a = (*&fp)(4);
    int b = (**pp)(5);
    return (a == 5 && b == 6 && (*fp)(7) == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 4
static int f(int x) { return x + 2; }
int main(void)
{
    int (*p)(int) = f;
    {
        int f = 10;
        int r = (*p)(3) + f;
        return r == 15 ? 0 : 1;
    }
}
#elif BUSTER_CASE == 5
int f(int x) { return x + 4; }
int main(void)
{
    int f = 9; int r;
    {
        int f(int);
        r = f(2);
    }
    return (f == 9 && r == 6) ? 0 : 1;
}
#elif BUSTER_CASE == 6
static int sum3(int a[3], int n);
static int sum3(int *a, int n) { return a[0] + a[1] + a[2] + n - 3; }
int main(void)
{
    int a[3] = { 4, 5, 6 };
    int (*fp)(int [3], int) = sum3;
    return ((*fp)(a, 3) == 15) ? 0 : 1;
}
#elif BUSTER_CASE == 7
static int ident(int);
static int ident(const int x);
static int ident(int x) { return x + 1; }
int main(void)
{
    int (*fp)(const int) = ident;
    return ((*fp)(7) == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 8
static int twice(int x) { return x * 2; }
static int (*pick(void))(int) { return &twice; }
int main(void)
{
    int (*fp)(int) = pick();
    int a = (*pick())(5);
    int b = pick()(5);
    return (fp == &twice && a == 10 && b == 10) ? 0 : 1;
}
#elif BUSTER_CASE == 9
static long f(int a, long b) { return (long)a * 1000L + b; }
static long (*get(int mask))(int, long) { return (mask & 1) ? &f : f; }
int main(void)
{
    long (*p)(int, long) = get(0);
    long a = (*get(1))(2, 3L);
    return (p == &f && a == 2003L && (*p)(4, 5L) == 4005L) ? 0 : 1;
}
#elif BUSTER_CASE == 10
static long addb(long a, long b) { return a + b; }
static long call(long (*fn)(long, long), long x, long y) { return (*fn)(x, y); }
int main(void)
{
    long (*fp)(long, long) = addb;
    long a = call(fp, 2L, 5L);
    long b = call(addb, 7L, 8L);
    return (a == 7L && b == 15L) ? 0 : 1;
}
#elif BUSTER_CASE == 11
static int bit(int x) { return x ^ 1; }
static int apply(int (*fn)(int), int x) { return fn(x); }
int main(void)
{
    int (*p)(int) = &bit;
    int a = apply(bit, 2);
    int b = apply(&bit, 3);
    int c = apply(p, 4);
    return (a == 3 && b == 2 && c == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 12
static int f(int x) { return x + 1; }
static int g(int x) { return x * 3; }
int main(void)
{
    int flag = f(0);
    int a = (flag ? f : g)(4);
    int b = (flag - 1 ? f : g)(5);
    return (a == 5 && b == 15) ? 0 : 1;
}
#elif BUSTER_CASE == 13
static long a(long x) { return x + 10L; }
static long b(long x) { return x - 10L; }
int main(void)
{
    long (*p)(long) = a;
    long (*q)(long) = b;
    long s = (1 ? p : q)(5L);
    long t = (0 ? p : q)(5L);
    return (s == 15L && t == -5L) ? 0 : 1;
}
#elif BUSTER_CASE == 14
typedef long LFn(long, long);
typedef LFn *LFnPtr;
static long mul(long x, long y) { return x * y; }
static LFnPtr pick(void) { return &mul; }
int main(void)
{
    LFn *p = mul;
    LFnPtr q = pick();
    return ((*p)(3L, 4L) == 12L && (*q)(5L, 6L) == 30L) ? 0 : 1;
}
#elif BUSTER_CASE == 15
struct Ops { int (*add)(int, int); int (*sub)(int, int); };
static int add(int a, int b) { return a + b; }
static int sub(int a, int b) { return a - b; }
int main(void)
{
    struct Ops ops = { add, &sub };
    return (ops.add(7, 4) == 11 && ops.sub(7, 4) == 3) ? 0 : 1;
}
#elif BUSTER_CASE == 16
static int one(int x) { return x + 1; }
static int two(int x) { return x + 2; }
static int (*table[2])(int) = { &one, two };
int main(void)
{
    return ((*table[0])(10) == 11 && table[1](10) == 12) ? 0 : 1;
}
#else
#error "BUSTER_CASE must select 1..16"
#endif
