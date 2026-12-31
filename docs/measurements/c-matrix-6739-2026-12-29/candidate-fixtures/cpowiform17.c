// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Differential controls for __builtin_powi, __builtin_powif and __builtin_powil (#6897).
// Build with -DBUSTER_CASE=1..16; each case returns 0 only if it passes.

#if BUSTER_CASE == 1
int main(void)
{
    volatile double x = -2.0;
    volatile int n = 3;
    volatile double r = __builtin_powi(x, n);
    return r != -8.0 || !_Generic(__builtin_powi(1.0, 1), double: 1, default: 0);
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile float x = -2.0f;
    volatile int n = 4;
    volatile float r = __builtin_powif(x, n);
    return r != 16.0f || !_Generic(__builtin_powif(1.0f, 1), float: 1, default: 0);
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile long double x = -2.0L;
    volatile int n = 5;
    volatile long double r = __builtin_powil(x, n);
    return r != -32.0L || !_Generic(__builtin_powil(1.0L, 1), long double: 1, default: 0);
}
#elif BUSTER_CASE == 4
int main(void)
{
    volatile double x = -2.0;
    volatile int n = 0;
    volatile double r = __builtin_powi(x, n);
    return r != 1.0 || !_Generic(__builtin_powi(1.0, 1), double: 1, default: 0);
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile float x = -2.0f;
    volatile int n = 0;
    volatile float r = __builtin_powif(x, n);
    return r != 1.0f || !_Generic(__builtin_powif(1.0f, 1), float: 1, default: 0);
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile long double x = -2.0L;
    volatile int n = 0;
    volatile long double r = __builtin_powil(x, n);
    return r != 1.0L || !_Generic(__builtin_powil(1.0L, 1), long double: 1, default: 0);
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile double x = 2.0;
    volatile int n = -1;
    volatile double r = __builtin_powi(x, n);
    return r != 0.5 || !_Generic(__builtin_powi(1.0, 1), double: 1, default: 0);
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile float x = -2.0f;
    volatile int n = -2;
    volatile float r = __builtin_powif(x, n);
    return r != 0.25f || !_Generic(__builtin_powif(1.0f, 1), float: 1, default: 0);
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile long double x = -2.0L;
    volatile int n = -3;
    volatile long double r = __builtin_powil(x, n);
    return r != -0.125L || !_Generic(__builtin_powil(1.0L, 1), long double: 1, default: 0);
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile double x = 0.5;
    volatile int n = -4;
    volatile double r = __builtin_powi(x, n);
    return r != 16.0 || !_Generic(__builtin_powi(1.0, 1), double: 1, default: 0);
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile float x = 2.0f;
    volatile int n = -20;
    volatile float r = __builtin_powif(x, n);
    return r != 9.5367431640625e-7f || !_Generic(__builtin_powif(1.0f, 1), float: 1, default: 0);
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile long double x = 2.0L;
    volatile int n = 30;
    volatile long double r = __builtin_powil(x, n);
    return r != 1073741824.0L || !_Generic(__builtin_powil(1.0L, 1), long double: 1, default: 0);
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile signed short n = -3;
    volatile float x = 2.0f;
    return __builtin_powi((double)x, n) != 0.125 || __builtin_powif(x, n) != 0.125f
        || __builtin_powil((long double)x, n) != 0.125L
        || !_Generic(__builtin_powi(1.0, 1), double: 1, default: 0)
        || !_Generic(__builtin_powif(1.0f, 1), float: 1, default: 0)
        || !_Generic(__builtin_powil(1.0L, 1), long double: 1, default: 0);
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile unsigned char n = 128;
    volatile float x = 0.0f;
    return __builtin_powi((double)x, n) != 0.0 || __builtin_powif(x, n) != 0.0f
        || __builtin_powil((long double)x, n) != 0.0L
        || !_Generic(__builtin_powi(1.0, 1), double: 1, default: 0)
        || !_Generic(__builtin_powif(1.0f, 1), float: 1, default: 0)
        || !_Generic(__builtin_powil(1.0L, 1), long double: 1, default: 0);
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile unsigned short n = 32768;
    volatile float x = 0.0f;
    return __builtin_powi((double)x, n) != 0.0 || __builtin_powif(x, n) != 0.0f
        || __builtin_powil((long double)x, n) != 0.0L
        || !_Generic(__builtin_powi(1.0, 1), double: 1, default: 0)
        || !_Generic(__builtin_powif(1.0f, 1), float: 1, default: 0)
        || !_Generic(__builtin_powil(1.0L, 1), long double: 1, default: 0);
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile int base_calls = 0, exp_calls = 0;
    volatile float x = -2.0f;
    return __builtin_powi((base_calls++, (double)x), (exp_calls++, 3)) != -8.0 || __builtin_powif((base_calls++, x), (exp_calls++, 4)) != 16.0f
        || __builtin_powil((base_calls++, (long double)x), (exp_calls++, 5)) != -32.0L || base_calls != 3 || exp_calls != 3
        || !_Generic(__builtin_powi(1.0, 1), double: 1, default: 0)
        || !_Generic(__builtin_powif(1.0f, 1), float: 1, default: 0)
        || !_Generic(__builtin_powil(1.0L, 1), long double: 1, default: 0);
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
