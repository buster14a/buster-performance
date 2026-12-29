// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

typedef double Legacy();
typedef double Typed(double);
static double half(double x) { return x * 0.5; }

#if BUSTER_CASE == 1
static double first();
static int check(float x) { return first(x) != 1.25; }
static double first(double x) { return half(x); }
#elif BUSTER_CASE == 2
static double first(x) double x; { return half(x); }
static int check(float x) { return first(x) != 1.25; }
#elif BUSTER_CASE == 3
static double first(x) float x; { return half(x); }
static int check(float x) { return first(x) != 1.25; }
#elif BUSTER_CASE == 4
static int check(float x) { Legacy *p = half; return p(x) != 1.25; }
#elif BUSTER_CASE == 5
static int check(float x) { Typed *p = half; return p(x) != 1.25; }
#elif BUSTER_CASE == 6
static int via(Legacy *f, float x) { return f(x) != 1.25; }
static int check(float x) { return via(half, x); }
#elif BUSTER_CASE == 7
static double first(double);
static double first();
static int check(float x) { return first(x) != 1.25; }
static double first(double x) { return half(x); }
#elif BUSTER_CASE == 8
static double first();
static double first(double);
static int check(float x) { return first(x) != 1.25; }
static double first(double x) { return half(x); }
#elif BUSTER_CASE == 9
static double first(a, b) int a; double b; { return a + half(b); }
static int check(float x) { signed char c = -1; return first(c, x) != 0.25; }
#elif BUSTER_CASE == 10
static int check(float x) { return half(x) != 1.25; }
#else
#error "define BUSTER_CASE"
#endif

int main(void)
{
    volatile float x = 2.5f;
    return check(x);
}
