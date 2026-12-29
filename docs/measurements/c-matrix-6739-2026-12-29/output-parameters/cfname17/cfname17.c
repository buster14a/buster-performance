// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Sixteen independent C17 controls for function names and function types (#6739).
// Compile with -std=c17 -DBUSTER_CASE=N for N in 1..16; each main returns 0 on success.

#if BUSTER_CASE == 1
int run(int x)
{
    return x == 7 && sizeof __func__ == 4 && __func__[0] == 'r' &&
        __func__[1] == 'u' && __func__[2] == 'n' && __func__[3] == '\0';
}
int main(void)
{
    return run(7) ? 0 : 1;
}
#elif BUSTER_CASE == 2
static int sub(int x)
{
    return x == 9 && sizeof __func__ == 4 && __func__[0] == 's' &&
        __func__[1] == 'u' && __func__[2] == 'b' && __func__[3] == '\0';
}
int main(void)
{
    return sub(9) ? 0 : 1;
}
#elif BUSTER_CASE == 3
extern inline int inl(int x)
{
    return x == 3 && sizeof __func__ == 4 && __func__[0] == 'i' &&
        __func__[1] == 'n' && __func__[2] == 'l' && __func__[3] == '\0';
}
int main(void)
{
    return inl(3) ? 0 : 1;
}
#elif BUSTER_CASE == 4
static int rec(int n)
{
    return (n == 0 ? 0 : rec(n - 1)) + (sizeof __func__ == 4 &&
        __func__[0] == 'r' && __func__[1] == 'e' &&
        __func__[2] == 'c' && __func__[3] == '\0');
}
int main(void)
{
    return rec(4) == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    return (sizeof __func__ == 5 && __func__[0] == 'm' &&
        __func__[1] == 'a' && __func__[2] == 'i' &&
        __func__[3] == 'n' && __func__[4] == '\0' &&
        _Generic(&__func__, const char (*)[5]: 1, default: 0)) ? 0 : 1;
}
#elif BUSTER_CASE == 6
static long twice(long x)
{
    return 2 * x;
}
int main(void)
{
    long (*fp)(long) = &twice;
    return (_Generic(&twice, long (*)(long): 1, default: 0) &&
        fp == &twice && fp(7) == 14) ? 0 : 1;
}
#elif BUSTER_CASE == 7
static int *pick(void)
{
    static int x = 6;
    return &x;
}
int main(void)
{
    int *(*fp)(void) = &pick;
    return (*fp() == 6 && _Generic(&pick, int *(*)(void): 1, default: 0)) ? 0 : 1;
}
#elif BUSTER_CASE == 8
static int first(int a[3])
{
    return sizeof a == 8 && a[1] == 7;
}
int main(void)
{
    int v[3] = { 4, 7, 9 };
    return (_Generic(&first, int (*)(int *): 1, default: 0) && first(v)) ? 0 : 1;
}
#elif BUSTER_CASE == 9
static int apply(int f(int), int x)
{
    return sizeof f == 8 && f == 0 && x == 5;
}
int main(void)
{
    return (_Generic(&apply, int (*)(int (*)(int), int): 1, default: 0) &&
        apply(0, 5)) ? 0 : 1;
}
#elif BUSTER_CASE == 10
int twice();
int twice(int x)
{
    return x * 2;
}
int main(void)
{
    return (twice(6) == 12 && _Generic(&twice, int (*)(int): 1, default: 0)) ? 0 : 1;
}
#elif BUSTER_CASE == 11
int none();
int none(void)
{
    return 5;
}
int main(void)
{
    int (*fp)(void) = &none;
    return (fp() == 5 && _Generic(&none, int (*)(void): 1, default: 0)) ? 0 : 1;
}
#elif BUSTER_CASE == 12
int mix();
static int (*mix_fp)(long, double) = mix;
int mix(long a, double b)
{
    return (int)(a + b);
}
int main(void)
{
    return (mix_fp(7L, 2.5) == 9 && _Generic(&mix, int (*)(long, double): 1, default: 0)) ? 0 : 1;
}
#elif BUSTER_CASE == 13
int adjust();
int adjust(int a[4], int f(int))
{
    return sizeof a == 8 && sizeof f == 8 && a == 0 && f == 0;
}
int main(void)
{
    return (adjust(0, 0) && _Generic(&adjust, int (*)(int *, int (*)(int)): 1, default: 0)) ? 0 : 1;
}
#elif BUSTER_CASE == 14
int narrow(int);
int narrow(x)
    char x;
{
    return sizeof x == 1 && x == 65;
}
int main(void)
{
    return (narrow(65) && _Generic(&narrow, int (*)(int): 1, default: 0)) ? 0 : 1;
}
#elif BUSTER_CASE == 15
int scale(double);
int scale(x)
    float x;
{
    return sizeof x == 4 && x == 0.25f;
}
int main(void)
{
    return (scale(0.25) && _Generic(&scale, int (*)(double): 1, default: 0)) ? 0 : 1;
}
#elif BUSTER_CASE == 16
int promote(x, y)
    float x;
    short y;
{
    return x == 1.5f && y == 7 && sizeof x == 4 && sizeof y == 2;
}
int main(void)
{
    return promote(1.5f, (short)7) ? 0 : 1;
}
#else
#error "BUSTER_CASE must select a case from 1 through 16"
#endif
