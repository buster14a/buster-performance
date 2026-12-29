// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Build one control with -DBUSTER_CASE=N. Link with the compiler runtime and libm.
#if BUSTER_CASE == 1
int main(void)
{
    volatile double x = 1.0;
    double y = __builtin_exp10(x);
    return !(y >= 9.9999 && y <= 10.0001) || !_Generic(__builtin_exp10(x), double: 1, default: 0);
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile float x = 1.0f;
    float y = __builtin_exp10f(x);
    return !(y >= 9.999f && y <= 10.001f) || !_Generic(__builtin_exp10f(x), float: 1, default: 0);
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile long double x = 1.0L;
    long double y = __builtin_exp10l(x);
    return !(y >= 9.9999L && y <= 10.0001L) || !_Generic(__builtin_exp10l(x), long double: 1, default: 0);
}
#elif BUSTER_CASE == 4
int main(void)
{
    volatile double x = 2.;
    volatile int k = -3;
    return __builtin_powi(x, k) != 0.125;
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile float x = 2.f;
    volatile int k = -3;
    return __builtin_powif(x, k) != 0.125f;
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile long double x = 2.L;
    volatile int k = -3;
    return __builtin_powil(x, k) != 0.125L;
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile int x = 2147483647;
    int r = 0;
    return !__builtin_sadd_overflow(x, 1, &r) || r != (-2147483647 - 1);
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile unsigned x = 0;
    unsigned r = 0;
    return !__builtin_usub_overflow(x, 1, &r) || r != ~0u;
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile long long x = 1LL << 62;
    long long r = 0;
    return !__builtin_smulll_overflow(x, 4, &r) || r != 0;
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile unsigned x = ~0u;
    unsigned c = 0;
    return __builtin_addc(x, 0, 1, &c) || c != 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile unsigned x = 0;
    unsigned c = 0;
    return __builtin_subc(x, 0, 1, &c) != ~0u || c != 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile unsigned x = 9u;
    return __builtin_stdc_bit_ceil(x) != 16u;
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile unsigned short x = 13;
    return __builtin_stdc_count_ones(x) != 3u;
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile unsigned char x = 8;
    return __builtin_stdc_leading_zeros(x) != 4u;
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile unsigned x = 0x80000001u;
    return __builtin_stdc_rotate_left(x, 1) != 3u;
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile unsigned x = 3;
    return __builtin_stdc_rotate_right(x, 1) != 0x80000001u;
}
#else
#error Select BUSTER_CASE
#endif
