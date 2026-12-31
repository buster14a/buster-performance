// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <math.h>

#if BUSTER_CASE == 1
int main(void)
{
    double r = __builtin_exp(0.0);
    return !(r == 1.0 && _Generic(__builtin_exp(0.0), double: 1, default: 0));
}
#elif BUSTER_CASE == 2
int main(void)
{
    float r = __builtin_expf(0.0f);
    return !(r == 1.0f && _Generic(__builtin_expf(0.0f), float: 1, default: 0));
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile long double x = 0.0L;
    long double r = __builtin_expl(x);
    return !(r == 1.0L && _Generic(__builtin_expl(x), long double: 1, default: 0));
}
#elif BUSTER_CASE == 4
int main(void)
{
    double r = __builtin_sqrt(4.0);
    return !(r == 2.0 && __builtin_sqrt(81.0) == 9.0 &&
             _Generic(__builtin_sqrt(4.0), double: 1, default: 0));
}
#elif BUSTER_CASE == 5
int main(void)
{
    float r = __builtin_sqrtf(9.0f);
    return !(r == 3.0f && __builtin_sqrtf(49.0f) == 7.0f &&
             _Generic(__builtin_sqrtf(9.0f), float: 1, default: 0));
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile long double x = 16.0L;
    long double r = __builtin_sqrtl(x);
    return !(r == 4.0L && __builtin_sqrtl(25.0L) == 5.0L &&
             _Generic(__builtin_sqrtl(x), long double: 1, default: 0));
}
#elif BUSTER_CASE == 7
int main(void)
{
    double r = __builtin_sin(0.0);
    return !(r == 0.0 && _Generic(__builtin_sin(0.0), double: 1, default: 0));
}
#elif BUSTER_CASE == 8
int main(void)
{
    float r = __builtin_sinf(0.0f);
    return !(r == 0.0f && _Generic(__builtin_sinf(0.0f), float: 1, default: 0));
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile long double x = 0.0L;
    long double r = __builtin_sinl(x);
    return !(r == 0.0L && _Generic(__builtin_sinl(x), long double: 1, default: 0));
}
#elif BUSTER_CASE == 10
int main(void)
{
    double r = __builtin_trunc(3.75);
    return !(r == 3.0 && __builtin_trunc(-3.75) == -3.0 &&
             _Generic(__builtin_trunc(3.75), double: 1, default: 0));
}
#elif BUSTER_CASE == 11
int main(void)
{
    float r = __builtin_truncf(3.75f);
    return !(r == 3.0f && __builtin_truncf(-3.75f) == -3.0f &&
             _Generic(__builtin_truncf(3.75f), float: 1, default: 0));
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile long double x = 3.75L;
    long double r = __builtin_truncl(x);
    return !(r == 3.0L && __builtin_truncl(-x) == -3.0L &&
             _Generic(__builtin_truncl(x), long double: 1, default: 0));
}
#elif BUSTER_CASE == 13
int main(void)
{
    int i = 4;
    unsigned u = 0;
    long n = 3;
    return !(__builtin_sqrt(i) == 2.0 && __builtin_exp(u) == 1.0 &&
             __builtin_sin(0) == 0.0 && __builtin_trunc(n) == 3.0 &&
             _Generic(__builtin_sqrt(i), double: 1, default: 0) &&
             _Generic(__builtin_exp(u), double: 1, default: 0));
}
#elif BUSTER_CASE == 14
int main(void)
{
    return !(__builtin_expf(0.0) == 1.0f && __builtin_sqrt(4.0f) == 2.0 &&
             __builtin_sinl(0.0) == 0.0L && __builtin_truncl(3.75f) == 3.0L &&
             _Generic(__builtin_expf(0.0), float: 1, default: 0) &&
             _Generic(__builtin_sqrt(4.0f), double: 1, default: 0) &&
             _Generic(__builtin_sinl(0.0), long double: 1, default: 0) &&
             _Generic(__builtin_truncl(3.75f), long double: 1, default: 0));
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile long double nz = -0.0L;
    return !((signbit(__builtin_sin(-0.0)) != 0) &&
             (signbit(__builtin_sin(0.0)) == 0) &&
             (signbit(__builtin_sinl(nz)) != 0) &&
             (signbit(__builtin_trunc(-0.5)) != 0) &&
             (signbit(__builtin_truncf(0.25f)) == 0) &&
             (signbit(__builtin_truncl(nz - 0.5L)) != 0));
}
#elif BUSTER_CASE == 16
int main(void)
{
    int hits = 0;
    volatile long double z = 0.0L;
    long double a = __builtin_expl((hits++, z));
    double b = __builtin_sqrt((hits++, 16));
    float c = __builtin_sinf((hits++, 0.0f));
    double d = __builtin_trunc((hits++, 3.75));
    return !(a == 1.0L && b == 4.0 && c == 0.0f && d == 3.0 && hits == 4);
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
