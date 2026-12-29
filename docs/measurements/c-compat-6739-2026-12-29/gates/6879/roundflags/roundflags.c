// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Nonfinite inputs, signed zero and exception flags on Linux x86-64.
#include <fenv.h>
#include <math.h>
#pragma STDC FENV_ACCESS ON

#if BUSTER_CASE == 1
int main(void)
{
    volatile double x = INFINITY;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile double result = __builtin_roundeven(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == INFINITY) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile double x = -INFINITY;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile double result = __builtin_roundeven(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == -INFINITY) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile double x = NAN;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile double result = __builtin_roundeven(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result != result) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 4
int main(void)
{
    volatile double x = -0.0;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile double result = __builtin_roundeven(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == 0 && __builtin_signbit(result)) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile double x = -0.25;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile double result = __builtin_roundeven(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == 0 && __builtin_signbit(result)) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile double x = 3.5;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile double result = __builtin_roundeven(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == 4) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile float x = INFINITY;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile float result = __builtin_roundevenf(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == INFINITY) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile float x = -INFINITY;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile float result = __builtin_roundevenf(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == -INFINITY) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile float x = NAN;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile float result = __builtin_roundevenf(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result != result) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile float x = -0.0;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile float result = __builtin_roundevenf(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == 0 && __builtin_signbit(result)) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile float x = -0.25;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile float result = __builtin_roundevenf(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == 0 && __builtin_signbit(result)) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile float x = 3.5;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile float result = __builtin_roundevenf(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == 4) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile long double x = INFINITY;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile long double result = __builtin_roundevenl(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == INFINITY) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile long double x = -INFINITY;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile long double result = __builtin_roundevenl(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == -INFINITY) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile long double x = NAN;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile long double result = __builtin_roundevenl(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result != result) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile long double x = -0.0;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile long double result = __builtin_roundevenl(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == 0 && __builtin_signbit(result)) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 17
int main(void)
{
    volatile long double x = -0.25;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile long double result = __builtin_roundevenl(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == 0 && __builtin_signbit(result)) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#elif BUSTER_CASE == 18
int main(void)
{
    volatile long double x = 3.5;
    int ready = feclearexcept(FE_ALL_EXCEPT);
    volatile long double result = __builtin_roundevenl(x);
    int flags = fetestexcept(FE_INVALID | FE_INEXACT);
    return (ready != 0) + 2 * !(result == 4) + 4 * ((flags & FE_INVALID) != 0) + 8 * ((flags & FE_INEXACT) != 0);
}
#else
#error Select BUSTER_CASE
#endif
