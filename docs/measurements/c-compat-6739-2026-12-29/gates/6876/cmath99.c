// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Standalone C17 cases for nexttoward, scalbln and remquo builtins; select with -DBUSTER_CASE=1..16.
_Static_assert(sizeof(int) == 4 && sizeof(long) == 8, "LP64 required");

#if BUSTER_CASE == 1
int main(void)
{
    volatile float x = 1.0f;
    volatile long double y = 0x1.000001p0L;
    _Static_assert(_Generic(__builtin_nexttowardf(x, y), float: 1, default: 0), "nexttowardf result");
    float r = __builtin_nexttowardf(x, y);
    return !(r == 0x1.000002p0f);
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile double x = 1.0;
    volatile long double y = 0x1.00000000000008p0L;
    _Static_assert(_Generic(__builtin_nexttoward(x, y), double: 1, default: 0), "nexttoward result");
    double r = __builtin_nexttoward(x, y);
    return !(r == 0x1.0000000000001p0);
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile long double x = 1.0L;
    volatile long double y = 2.0L;
    _Static_assert(_Generic(__builtin_nexttowardl(x, y), long double: 1, default: 0), "nexttowardl result");
    long double r = __builtin_nexttowardl(x, y);
    return !(r == 0x1.0000000000000002p0L);
}
#elif BUSTER_CASE == 4
int main(void)
{
    volatile int x = 1;
    volatile float y = 2.0f;
    _Static_assert(_Generic(__builtin_nexttoward(x, y), double: 1, default: 0), "nexttoward conversion");
    double r = __builtin_nexttoward(x, y);
    return !(r == 0x1.0000000000001p0);
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile float x = 1.5f;
    volatile long n = 3L;
    _Static_assert(_Generic(__builtin_scalblnf(x, n), float: 1, default: 0), "scalblnf result");
    float r = __builtin_scalblnf(x, n);
    return !(r == 12.0f);
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile double x = 3.0;
    volatile long n = -2L;
    _Static_assert(_Generic(__builtin_scalbln(x, n), double: 1, default: 0), "scalbln result");
    double r = __builtin_scalbln(x, n);
    return !(r == 0.75);
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile long double x = -1.25L;
    volatile long n = 2L;
    _Static_assert(_Generic(__builtin_scalblnl(x, n), long double: 1, default: 0), "scalblnl result");
    long double r = __builtin_scalblnl(x, n);
    return !(r == -5.0L);
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile int x = 3;
    volatile short n = 2;
    _Static_assert(_Generic(__builtin_scalblnf(x, n), float: 1, default: 0), "scalblnf conversion");
    float r = __builtin_scalblnf(x, n);
    return !(r == 12.0f);
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile float x = -14.0f;
    volatile float y = 4.0f;
    volatile int evals = 0;
    int q = 0;
    float r = __builtin_remquof(x, y, (evals++, &q));
    return !(evals == 1 && r == 2.0f && q < 0 && ((0u - (unsigned)q) & 7u) == 4u);
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile double x = 14.0;
    volatile double y = 4.0;
    int q = 0;
    _Static_assert(_Generic(__builtin_remquo(x, y, &q), double: 1, default: 0), "remquo result");
    double r = __builtin_remquo(x, y, &q);
    return !(r == -2.0 && q > 0 && (((unsigned)q) & 7u) == 4u);
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile long double x = -83.0L;
    volatile long double y = 8.0L;
    int q = 0;
    _Static_assert(_Generic(__builtin_remquol(x, y, &q), long double: 1, default: 0), "remquol result");
    long double r = __builtin_remquol(x, y, &q);
    return !(r == -3.0L && q < 0 && ((0u - (unsigned)q) & 7u) == 2u);
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile float x = 5.0f;
    volatile int y = 2;
    int q = 0;
    _Static_assert(_Generic(__builtin_remquo(x, y, &q), double: 1, default: 0), "remquo conversion");
    double r = __builtin_remquo(x, y, &q);
    return !(r == 1.0 && q > 0 && (((unsigned)q) & 7u) == 2u);
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile float x = 1.5f;
    volatile short n = 2;
    _Static_assert(_Generic(__builtin_scalbln(x, n), double: 1, default: 0), "scalbln conversion");
    double r = __builtin_scalbln(x, n);
    return !(r == 6.0);
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile int x = -3;
    volatile unsigned short n = 2;
    _Static_assert(_Generic(__builtin_scalblnl(x, n), long double: 1, default: 0), "scalblnl conversion");
    long double r = __builtin_scalblnl(x, n);
    return !(r == -12.0L);
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile float x = -29.0f;
    volatile float y = 3.0f;
    int q = 0;
    _Static_assert(_Generic(__builtin_remquof(x, y, &q), float: 1, default: 0), "remquof result");
    float r = __builtin_remquof(x, y, &q);
    return !(r == 1.0f && q < 0 && ((0u - (unsigned)q) & 7u) == 2u);
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile double x = -21.0;
    volatile double y = 4.0;
    int q = 0;
    double r = __builtin_remquo(x, y, &q);
    return !(r == -1.0 && q < 0 && ((0u - (unsigned)q) & 7u) == 5u);
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
