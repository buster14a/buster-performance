// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if BUSTER_CASE == 1
int main(void)
{
    float ip;
    float frac = __builtin_modff(1.5f, &ip);
    return !(ip == 1.0f && frac == 0.5f);
}
#elif BUSTER_CASE == 2
int main(void)
{
    float ip;
    float frac = __builtin_modff(0.75f, &ip);
    return !(ip == 0.0f && frac == 0.75f && !__builtin_signbit(ip));
}
#elif BUSTER_CASE == 3
int main(void)
{
    double ip;
    double frac = __builtin_modf(7.375, &ip);
    return !(ip == 7.0 && frac == 0.375);
}
#elif BUSTER_CASE == 4
int main(void)
{
    double ip;
    double frac = __builtin_modf(0.625, &ip);
    return !(ip == 0.0 && frac == 0.625 && !__builtin_signbit(ip));
}
#elif BUSTER_CASE == 5
int main(void)
{
    long double ip;
    long double frac = __builtin_modfl(3.25L, &ip);
    return !(ip == 3.0L && frac == 0.25L);
}
#elif BUSTER_CASE == 6
int main(void)
{
    long double ip;
    long double frac = __builtin_modfl(0.125L, &ip);
    return !(ip == 0.0L && frac == 0.125L && !__builtin_signbit(ip));
}
#elif BUSTER_CASE == 7
int main(void)
{
    float ip;
    float frac = __builtin_modff(-4.75f, &ip);
    return !(ip == -4.0f && frac == -0.75f);
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile double x = -5.125;
    double ip;
    double frac = __builtin_modf(x, &ip);
    return !(ip == -5.0 && frac == -0.125);
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile long double x = -6.5L;
    long double ip;
    long double frac = __builtin_modfl(x, &ip);
    return !(ip == -6.0L && frac == -0.5L);
}
#elif BUSTER_CASE == 10
int main(void)
{
    float ip;
    float frac = __builtin_modff(-0.0f, &ip);
    return !(__builtin_signbit(ip) && __builtin_signbit(frac) &&
             ip == 0.0f && frac == 0.0f);
}
#elif BUSTER_CASE == 11
int main(void)
{
    double ip;
    double frac = __builtin_modf(-0.5, &ip);
    return !(__builtin_signbit(ip) && __builtin_signbit(frac) &&
             ip == 0.0 && frac == -0.5);
}
#elif BUSTER_CASE == 12
int main(void)
{
    long double ip;
    long double frac = __builtin_modfl(-2.0L, &ip);
    return !(ip == -2.0L && frac == 0.0L && __builtin_signbit(ip) &&
             __builtin_signbit(frac));
}
#elif BUSTER_CASE == 13
int main(void)
{
    float f = 0.0f; double d = 0.0; long double ld = 0.0L;
    if (!_Generic(__builtin_modff(0.5f, &f), float: 1, default: 0))
        return 1;
    if (!_Generic(__builtin_modf(0.5, &d), double: 1, default: 0))
        return 2;
    return !_Generic(__builtin_modfl(0.5L, &ld), long double: 1, default: 0);
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile float x = 1.25f;
    float ip;
    float frac = __builtin_modff(x, &ip);
    return !(ip == 1.0f && frac == 0.25f);
}
#elif BUSTER_CASE == 15
int main(void)
{
    float fi; double di; long double li;
    __builtin_modff(-4.25f, &fi);
    __builtin_modf(5.5, &di);
    __builtin_modfl(-7.75L, &li);
    return !(fi == -4.0f && di == 5.0 && li == -7.0L);
}
#elif BUSTER_CASE == 16
int main(void)
{
    float ip[2] = {0};
    float *p = ip;
    float frac = __builtin_modff(-3.75f, p++);
    return !(frac == -0.75f && ip[0] == -3.0f && ip[1] == 0.0f &&
             p == &ip[1]);
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
