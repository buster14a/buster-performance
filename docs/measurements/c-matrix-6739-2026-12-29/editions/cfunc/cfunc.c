// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Build one valid C99 declarator case with -DBUSTER_CASE=1..16.
#if BUSTER_CASE == 1
int add(int a, int b) { return a + b; }
int mul(int a, int b) { return a * b; }
int (*choose(int which))(int, int) { return which ? &mul : &add; }
int main(void)
{
    return choose(0)(6, 7) != 13 || choose(1)(6, 7) != 42;
}
#elif BUSTER_CASE == 2
int rows[2][3] = {{1, 2, 3}, {4, 5, 6}};
int (*row(int which))[3]
{
    return which ? &rows[1] : &rows[0];
}
int main(void)
{
    return (*row(0))[1] != 2 || (*row(1))[2] != 6;
}
#elif BUSTER_CASE == 3
int head(int a[10])
{
    return sizeof(*(&a)) == sizeof(int *) && a[2] == 3;
}
int main(void)
{
    int a[3] = {1, 2, 3};
    return head(a) ? 0 : 1;
}
#elif BUSTER_CASE == 4
int check(int a[4][3])
{
    return a[1][2] == 7;
}
int main(void)
{
    int m[2][3] = {{0}, {0, 0, 7}};
    return check(m) ? 0 : 1;
}
#elif BUSTER_CASE == 5
int sum3(int a[static 3])
{
    return a[0] + a[1] + a[2];
}
int main(void)
{
    int a[3] = {10, 20, 12};
    return sum3(a) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 6
int total(int a[static const 3])
{
    return a[0] + a[1] + a[2];
}
int main(void)
{
    int a[3] = {11, 12, 19};
    return total(a) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 7
typedef int Unary(int);
int inc(int x) { return x + 1; }
int apply(Unary fn, int x)
{
    return sizeof fn == sizeof(Unary *) && fn(x) == x + 1;
}
int main(void)
{
    return apply(inc, 41) ? 0 : 1;
}
#elif BUSTER_CASE == 8
int inc(int x) { return x + 1; }
int apply(int fn(int), int x);
int apply(int (*fn)(int), int x)
{
    return sizeof fn == sizeof(int (*)(int)) && fn(x) == x + 1;
}
int main(void)
{
    return apply(inc, 41) ? 0 : 1;
}
#elif BUSTER_CASE == 9
int add(int *restrict a, int *restrict b)
{
    return *a + *b;
}
int main(void)
{
    int a = 40, b = 2;
    return add(&a, &b) != 42;
}
#elif BUSTER_CASE == 10
int sum(int a[restrict 3])
{
    return a[0] + a[1] + a[2];
}
int main(void)
{
    int a[3] = {10, 20, 12};
    return sum(a) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 11
int mix(int, int);
int mix(const int, const int);
int mix(int a, int b)
{
    return a * 10 + b;
}
int main(void)
{
    return mix(4, 2) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 12
int pick(int a[const 4]);
int pick(int *a)
{
    return a[2];
}
int main(void)
{
    int a[3] = {4, 5, 6};
    return pick(a) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 13
typedef int (*Unary)(int);
int inc(int x) { return x + 1; }
int main(void)
{
    Unary f = &inc;
    return f(41) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 14
typedef int (*Unary)(int);
int inc(int x) { return x + 1; }
int twice(int x) { return x * 2; }
int main(void)
{
    Unary outer = &twice, inner = &inc;
    return outer(inner(20)) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 15
typedef int (*Unary)(int);
int inc(int x) { return x + 1; }
int dec(int x) { return x - 1; }
Unary choose(int which) { return which ? &dec : &inc; }
int main(void)
{
    return choose(0)(41) != 42 || choose(1)(42) != 41;
}
#elif BUSTER_CASE == 16
typedef int Unary(int);
int inc(int x) { return x + 1; }
int apply(Unary fn, Unary *outer, int x)
{
    return outer(fn(x)) != 42;
}
int main(void)
{
    return apply(inc, inc, 40);
}
#else
#error "define BUSTER_CASE to an integer from 1 through 16"
#endif
