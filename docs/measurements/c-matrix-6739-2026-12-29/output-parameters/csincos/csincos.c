// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// GNU17 differential controls for __builtin_sincosf, __builtin_sincos and __builtin_sincosl.
// Compile with -std=gnu17 -DBUSTER_CASE=1..16 and link -lm; exit status 0 is pass.
#if BUSTER_CASE == 1
int main(void)
{
    volatile float x = 0.0f;
    float s = 2.0f, c = 2.0f;
    __builtin_sincosf(x, &s, &c);
    return !(s == 0.0f && !__builtin_signbit(s) && c == 1.0f && !__builtin_signbit(c));
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile double x = 0.0;
    double s = 2.0, c = 2.0;
    __builtin_sincos(x, &s, &c);
    return !(s == 0.0 && !__builtin_signbit(s) && c == 1.0 && !__builtin_signbit(c));
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile long double x = 0.0L;
    long double s = 2.0L, c = 2.0L;
    __builtin_sincosl(x, &s, &c);
    return !(s == 0.0L && !__builtin_signbit(s) && c == 1.0L && !__builtin_signbit(c));
}
#elif BUSTER_CASE == 4
int main(void)
{
    volatile float x = -0.0f;
    float s = 2.0f, c = 2.0f;
    __builtin_sincosf(x, &s, &c);
    return !(s == 0.0f && __builtin_signbit(s) && c == 1.0f && !__builtin_signbit(c));
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile double x = -0.0;
    double s = 2.0, c = 2.0;
    __builtin_sincos(x, &s, &c);
    return !(s == 0.0 && __builtin_signbit(s) && c == 1.0 && !__builtin_signbit(c));
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile long double x = -0.0L;
    long double s = 2.0L, c = 2.0L;
    __builtin_sincosl(x, &s, &c);
    return !(s == 0.0L && __builtin_signbit(s) && c == 1.0L && !__builtin_signbit(c));
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile float x = 0.25f;
    float s = 2.0f, c = 2.0f;
    __builtin_sincosf(x, &s, &c);
    float ds = s - 0.24740396f, dc = c - 0.96891242f;
    return !(ds > -1e-6f && ds < 1e-6f && dc > -1e-6f && dc < 1e-6f);
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile double x = 0.25;
    double s = 2.0, c = 2.0;
    __builtin_sincos(x, &s, &c);
    double ds = s - 0.247403959254523, dc = c - 0.968912421710645;
    return !(ds > -1e-12 && ds < 1e-12 && dc > -1e-12 && dc < 1e-12);
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile long double x = 0.25L;
    long double s = 2.0L, c = 2.0L;
    __builtin_sincosl(x, &s, &c);
    long double ds = s - 0.24740395925452292965L, dc = c - 0.96891242171064472704L;
    return !(ds > -1e-15L && ds < 1e-15L && dc > -1e-15L && dc < 1e-15L);
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile float x = 1.0f;
    float s = 2.0f, c = 2.0f;
    __builtin_sincosf(x, &s, &c);
    return !(s > 0.841f && s < 0.842f && c > 0.540f && c < 0.541f);
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile double x = 1.0;
    double s = 2.0, c = 2.0;
    __builtin_sincos(x, &s, &c);
    return !(s > 0.841 && s < 0.842 && c > 0.540 && c < 0.541);
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile long double x = 1.0L;
    long double s = 2.0L, c = 2.0L;
    __builtin_sincosl(x, &s, &c);
    return !(s > 0.841L && s < 0.842L && c > 0.540L && c < 0.541L);
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile int n = 0;
    volatile float x = 0.25f;
    float s = 2.0f, c = 2.0f;
    __builtin_sincosf((++n, x), &s, &c);
    return !(n == 1 && s > 0.24f && s < 0.25f && c > 0.96f && c < 0.97f);
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile int n = 0;
    volatile double x = 0.25;
    double s = 2.0, c = 2.0;
    __builtin_sincos((++n, x), &s, &c);
    return !(n == 1 && s > 0.24 && s < 0.25 && c > 0.96 && c < 0.97);
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile int n = 0;
    volatile long double x = 0.25L;
    long double s = 2.0L, c = 2.0L;
    __builtin_sincosl((++n, x), &s, &c);
    return !(n == 1 && s > 0.24L && s < 0.25L && c > 0.96L && c < 0.97L);
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile float xf = 0.25f; volatile double xd = 0.25; volatile long double xl = 0.25L;
    float fs = 2.0f, fc = 2.0f; double ds = 2.0, dc = 2.0; long double ls = 2.0L, lc = 2.0L;
    __builtin_sincosf(xf, &fs, &fc); __builtin_sincos(xd, &ds, &dc); __builtin_sincosl(xl, &ls, &lc);
    return !(fs > 0.24f && fs < 0.25f && fc > 0.96f && fc < 0.97f
        && ds > 0.24 && ds < 0.25 && dc > 0.96 && dc < 0.97
        && ls > 0.24L && ls < 0.25L && lc > 0.96L && lc < 0.97L);
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
