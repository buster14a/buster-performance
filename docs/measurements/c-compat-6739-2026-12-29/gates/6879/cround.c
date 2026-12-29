// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C17 roundeven builtin controls selected by -DBUSTER_CASE=1..16; link with -lm.
#include <fenv.h>
#pragma STDC FENV_ACCESS ON

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to 1..16"
#elif BUSTER_CASE == 1
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_TONEAREST) : -1;
    volatile double a = 2.5, b = 3.5, c = -2.5, d = -3.5;
    int ok = __builtin_roundeven(a) == 2.0 && __builtin_roundeven(b) == 4.0
          && __builtin_roundeven(c) == -2.0 && __builtin_roundeven(d) == -4.0
          && _Generic(__builtin_roundeven(a), double: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_TONEAREST) : -1;
    volatile float a = 2.5f, b = 3.5f, c = -2.5f, d = -3.5f;
    int ok = __builtin_roundevenf(a) == 2.0f && __builtin_roundevenf(b) == 4.0f
          && __builtin_roundevenf(c) == -2.0f && __builtin_roundevenf(d) == -4.0f
          && _Generic(__builtin_roundevenf(a), float: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_TONEAREST) : -1;
    volatile long double a = 2.5L, b = 3.5L, c = -2.5L, d = -3.5L;
    int ok = __builtin_roundevenl(a) == 2.0L && __builtin_roundevenl(b) == 4.0L
          && __builtin_roundevenl(c) == -2.0L && __builtin_roundevenl(d) == -4.0L
          && _Generic(__builtin_roundevenl(a), long double: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_UPWARD) : -1;
    volatile double a = 2.5, b = 3.5, c = -2.5, d = -3.5;
    int ok = __builtin_roundeven(a) == 2.0 && __builtin_roundeven(b) == 4.0
          && __builtin_roundeven(c) == -2.0 && __builtin_roundeven(d) == -4.0
          && _Generic(__builtin_roundeven(a), double: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_UPWARD) : -1;
    volatile float a = 2.5f, b = 3.5f, c = -2.5f, d = -3.5f;
    int ok = __builtin_roundevenf(a) == 2.0f && __builtin_roundevenf(b) == 4.0f
          && __builtin_roundevenf(c) == -2.0f && __builtin_roundevenf(d) == -4.0f
          && _Generic(__builtin_roundevenf(a), float: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_UPWARD) : -1;
    volatile long double a = 2.5L, b = 3.5L, c = -2.5L, d = -3.5L;
    int ok = __builtin_roundevenl(a) == 2.0L && __builtin_roundevenl(b) == 4.0L
          && __builtin_roundevenl(c) == -2.0L && __builtin_roundevenl(d) == -4.0L
          && _Generic(__builtin_roundevenl(a), long double: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_DOWNWARD) : -1;
    volatile double a = 2.5, b = 3.5, c = -2.5, d = -3.5;
    int ok = __builtin_roundeven(a) == 2.0 && __builtin_roundeven(b) == 4.0
          && __builtin_roundeven(c) == -2.0 && __builtin_roundeven(d) == -4.0
          && _Generic(__builtin_roundeven(a), double: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 8
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_DOWNWARD) : -1;
    volatile float a = 2.5f, b = 3.5f, c = -2.5f, d = -3.5f;
    int ok = __builtin_roundevenf(a) == 2.0f && __builtin_roundevenf(b) == 4.0f
          && __builtin_roundevenf(c) == -2.0f && __builtin_roundevenf(d) == -4.0f
          && _Generic(__builtin_roundevenf(a), float: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 9
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_DOWNWARD) : -1;
    volatile long double a = 2.5L, b = 3.5L, c = -2.5L, d = -3.5L;
    int ok = __builtin_roundevenl(a) == 2.0L && __builtin_roundevenl(b) == 4.0L
          && __builtin_roundevenl(c) == -2.0L && __builtin_roundevenl(d) == -4.0L
          && _Generic(__builtin_roundevenl(a), long double: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 10
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_TOWARDZERO) : -1;
    volatile double a = 2.5, b = 3.5, c = -2.5, d = -3.5;
    int ok = __builtin_roundeven(a) == 2.0 && __builtin_roundeven(b) == 4.0
          && __builtin_roundeven(c) == -2.0 && __builtin_roundeven(d) == -4.0
          && _Generic(__builtin_roundeven(a), double: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_TOWARDZERO) : -1;
    volatile float a = 2.5f, b = 3.5f, c = -2.5f, d = -3.5f;
    int ok = __builtin_roundevenf(a) == 2.0f && __builtin_roundevenf(b) == 4.0f
          && __builtin_roundevenf(c) == -2.0f && __builtin_roundevenf(d) == -4.0f
          && _Generic(__builtin_roundevenf(a), float: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_TOWARDZERO) : -1;
    volatile long double a = 2.5L, b = 3.5L, c = -2.5L, d = -3.5L;
    int ok = __builtin_roundevenl(a) == 2.0L && __builtin_roundevenl(b) == 4.0L
          && __builtin_roundevenl(c) == -2.0L && __builtin_roundevenl(d) == -4.0L
          && _Generic(__builtin_roundevenl(a), long double: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_UPWARD) : -1;
    volatile double n = -0.25, p = 0.25;
    int ok = __builtin_signbit(__builtin_roundevenf((float)n)) && __builtin_roundevenf((float)n) == 0.0f
          && __builtin_signbit(__builtin_roundeven(n)) && __builtin_roundeven(n) == 0.0
          && __builtin_signbit(__builtin_roundevenl(n)) && __builtin_roundevenl(n) == 0.0L
          && !__builtin_signbit(__builtin_roundeven(p)) && __builtin_roundeven(p) == 0.0;
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_DOWNWARD) : -1;
    volatile double d = 2.75, e = -2.25;
    int ok = __builtin_roundeven(d) == 3.0 && __builtin_roundeven(e) == -2.0
          && __builtin_roundevenf((float)d) == 3.0f && __builtin_roundevenl(e) == -2.0L
          && __builtin_roundevenl(4.0L) == 4.0L;
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 15
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_TOWARDZERO) : -1;
    volatile double d = 3.5;
    volatile int i = 5;
    int ok = __builtin_roundevenf(d) == 4.0f && _Generic(__builtin_roundevenf(d), float: 1, default: 0)
          && __builtin_roundeven(i) == 5.0 && _Generic(__builtin_roundeven(i), double: 1, default: 0)
          && __builtin_roundevenl(d) == 4.0L && _Generic(__builtin_roundevenl(d), long double: 1, default: 0);
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int saved = fegetround(), set = saved >= 0 ? fesetround(FE_TOWARDZERO) : -1, calls = 0;
    double d = __builtin_roundeven((calls += 1, 3.5));
    float f = __builtin_roundevenf((calls += 1, 3.5f));
    long double l = __builtin_roundevenl((calls += 1, -3.5L));
    int ok = calls == 3 && d == 4.0 && f == 4.0f && l == -4.0L;
    return saved < 0 || fesetround(saved) != 0 || set != 0 || !ok;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
