/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
#if BUSTER_CASE == 1
static int add1(int x) { return x + 1; }
int main(void)
{
    int (*p)(int) = add1;
    int (*q)(int) = &add1;
    return p(41) != 42 || (*q)(41) != 42;
}
#elif BUSTER_CASE == 2
static int twice(int x) { return x * 2; }
static int apply(int (*f)(int), int v) { return f(v); }
int main(void)
{
    return apply(twice, 21) != 42;
}
#elif BUSTER_CASE == 3
typedef int (*Fn)(int);
static int neg(int x) { return -x; }
static Fn pick(void) { return &neg; }
int main(void)
{
    Fn f = pick();
    return f(7) != -7;
}
#elif BUSTER_CASE == 4
static int f0(int x) { return x; }
static int f1(int x) { return x + 10; }
int main(void)
{
    int (*tab[2])(int) = { f0, f1 };
    return tab[0](5) != 5 || tab[1](5) != 15;
}
#elif BUSTER_CASE == 5
static int inc(int x) { return x + 1; }
static int apply2(int (*f)(int), int v) { return f(f(v)); }
int main(void)
{
    int (*p)(int (*)(int), int) = apply2;
    return p(inc, 40) != 42;
}
#elif BUSTER_CASE == 6
typedef int (*Op)(int, int);
static int add(int a, int b) { return a + b; }
static int sub(int a, int b) { return a - b; }
int main(void)
{
    Op p = add;
    Op q = sub;
    return p != add || p == q || p == 0 || q(9, 4) != 5;
}
#elif BUSTER_CASE == 7
typedef int (*Unary)(int);
struct Box { Unary fn; int arg; };
static int square(int x) { return x * x; }
static int run(const struct Box *b) { return b->fn(b->arg); }
int main(void)
{
    struct Box b = { square, 6 };
    return run(&b) != 36;
}
#elif BUSTER_CASE == 8
typedef int (*Fn)(int);
static int inc(int x) { return x + 1; }
static int dec(int x) { return x - 1; }
static int run(int up, int v) { Fn f = up ? &inc : &dec; return f(v); }
int main(void)
{
    return run(1, 10) != 11 || run(0, 10) != 9;
}
#elif BUSTER_CASE == 9
static int mix(c, s) char c; short s; { return c + s; }
int main(void)
{
    int (*p)(int, int) = mix;
    return p(2, 40) != 42;
}
#elif BUSTER_CASE == 10
static int bump(x) int x; { return x + 1; }
static int apply(int (*f)(int), int v) { return f(v); }
int main(void)
{
    return apply(bump, 41) != 42;
}
#elif BUSTER_CASE == 11
static int inc(int x) { return x + 1; }
static int kapply(f, v) int (*f)(int); int v; { return f(v); }
int main(void)
{
    int (*p)(int (*)(int), int) = kapply;
    return p(inc, 41) != 42;
}
#elif BUSTER_CASE == 12
static int old_none() { return 42; }
int main(void)
{
    int (*p)(void) = old_none;
    return p() != 42 || old_none() != 42;
}
#elif BUSTER_CASE == 13
typedef int (*Fn)(int);
static int inc(int x) { return x + 1; }
static Fn choose(which) int which; { return which ? &inc : 0; }
int main(void)
{
    return choose(1)(41) != 42 || choose(0) != 0;
}
#elif BUSTER_CASE == 14
static double hold(x) float x; { return x; }
int main(void)
{
    double (*p)(double) = hold;
    return p(16777217.0) != 16777216.0 || hold(5.0) != 5.0;
}
#elif BUSTER_CASE == 15
static int pack(a, b) unsigned char a; signed char b; { return (int)a * 10 + (int)b; }
int main(void)
{
    int (*p)(int, int) = pack;
    return p(20, 3) != 203 || p(200, -5) != 1995;
}
#elif BUSTER_CASE == 16
static int inc(x) int x; { return x + 1; }
static int krun(f, s) int (*f)(int); short s; { return f(s); }
int main(void)
{
    int (*p)(int (*)(int), int) = krun;
    return p(inc, 41) != 42;
}
#else
#error BUSTER_CASE must be in 1..16
#endif
