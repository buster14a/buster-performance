// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Select one independent control with -DBUSTER_CASE=1..16 and link with -lm.

#if BUSTER_CASE == 1
int main(void)
{
    _Static_assert(_Generic(__builtin_exp10(0.0), double: 1, default: 0), "double return");
    volatile double x = 0.0;
    volatile double y = __builtin_exp10(x);
    return (y > 0.999999 && y < 1.000001) ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile double x = -0.0;
    volatile double y = __builtin_exp10(x);
    return (y > 0.999999 && y < 1.000001) ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    _Static_assert(_Generic(__builtin_exp10f(0.0f), float: 1, default: 0), "float return");
    volatile float p = 0.0f;
    volatile float n = -0.0f;
    volatile float a = __builtin_exp10f(p);
    volatile float b = __builtin_exp10f(n);
    return (a > 0.99999f && a < 1.00001f && b > 0.99999f && b < 1.00001f) ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    _Static_assert(_Generic(__builtin_exp10l(0.0L), long double: 1, default: 0), "long double return");
    volatile long double p = 0.0L;
    volatile long double n = -0.0L;
    volatile long double a = __builtin_exp10l(p);
    volatile long double b = __builtin_exp10l(n);
    return (a > 0.999999L && a < 1.000001L && b > 0.999999L && b < 1.000001L) ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile int n = 2;
    volatile double y = __builtin_exp10(n);
    return (y > 99.9999 && y < 100.0001) ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile int n = -2;
    volatile float y = __builtin_exp10f(n);
    return (y > 0.0099999f && y < 0.0100001f) ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile int n = 3;
    volatile long double y = __builtin_exp10l(n);
    return (y > 999.999L && y < 1000.001L) ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile int n = 0;
    volatile double y = __builtin_exp10((n++, 1.0));
    return (n == 1 && y > 9.99999 && y < 10.00001) ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile int n = 0;
    volatile float y = __builtin_exp10f((n += 1, 2.0f));
    return (n == 1 && y > 99.999f && y < 100.001f) ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile int n = 0;
    volatile long double y = __builtin_exp10l((n++, -1.0L));
    return (n == 1 && y > 0.09999999L && y < 0.10000001L) ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile double x = 0.5;
    volatile double y = __builtin_exp10(x);
    return (y > 3.162274 && y < 3.162281) ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile double x = -1.5;
    volatile double y = __builtin_exp10(x);
    return (y > 0.03162274 && y < 0.03162281) ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile float x = 1.5f;
    volatile float y = __builtin_exp10f(x);
    return (y > 31.6224f && y < 31.6232f) ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile float x = -0.5f;
    volatile float y = __builtin_exp10f(x);
    return (y > 0.316224f && y < 0.316232f) ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile long double x = 2.5L;
    volatile long double y = __builtin_exp10l(x);
    return (y > 316.22773L && y < 316.22780L) ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile long double x = -1.5L;
    volatile long double y = __builtin_exp10l(x);
    return (y > 0.031622773L && y < 0.031622780L) ? 0 : 1;
}
#else
#error "BUSTER_CASE must be defined to 1..16"
#endif
