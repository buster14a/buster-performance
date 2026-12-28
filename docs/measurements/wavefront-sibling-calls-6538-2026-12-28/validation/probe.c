// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Build with buster-opt. The probes in the other TU are ordinary (non-tail) calls.
void sample(unsigned id);
__attribute__((noinline)) long left(long n, long a, long b);
__attribute__((noinline)) long right(long n, long a, long b)
{
    sample(1);
    return n ? left(n - 1, b, a) : 100 * a + b;
}
long left(long n, long a, long b)
{
    sample(0);
    return n ? right(n - 1, b, a) : 100 * a + b;
}

typedef long (*Cycle)(long, long, long, long, long, long, long, long);
extern Cycle volatile step;
long around(long n, long a, long b, long c, long d, long e, long f, long g)
{
    sample(2);
    return n ? step(n - 1, b, c, d, e, f, g, a)
             : (((((a*10+b)*10+c)*10+d)*10+e)*10+f)*10+g;
}

// A target live across a previous call. Some incoming register arguments must spill.
long drive(Cycle fn, long n, long a, long b, long c, long d, long e, long f, long g)
{
    sample(3);
    return fn(n, a, b, c, d, e, f, g);
}

typedef double (*Ten)(double, double, double, double, double, double, double, double, double, double);
double floating(Ten fn, double a, double b, double c, double d, double e, double f, double g, double h, double i, double j)
{
    return fn(j, i, h, g, f, e, d, c, b, a);
}

long raise_from_cpp(long);
__attribute__((noinline)) long transfer(long n) { return raise_from_cpp(n); }
__attribute__((noinline)) long relay(long (*fn)(long), long n)
{
    return n ? fn(n) : 3;
}
long outer(long (*fn)(long), long n)
{
    return relay(fn, n) + n;
}
