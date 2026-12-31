// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* ISO C99 <tgmath.h> real type-generic math cases, selected by BUSTER_CASE. */
#include <tgmath.h>

#if BUSTER_CASE == 1
int main(void)
{
    float x = -3.25f;
    float r = fabs(x);
    return !(sizeof(fabs(x)) == sizeof(float) && r == 3.25f);
}
#elif BUSTER_CASE == 2
int main(void)
{
    double x = 16.0;
    double r = sqrt(x);
    return !(sizeof(sqrt(x)) == sizeof(double) && r == 4.0);
}
#elif BUSTER_CASE == 3
int main(void)
{
    long double x = 2.25L;
    long double r = sqrt(x);
    return !(sizeof(sqrt(x)) == sizeof(long double) && r == 1.5L);
}
#elif BUSTER_CASE == 4
int main(void)
{
    int x = -7;
    double r = fabs(x);
    return !(sizeof(fabs(x)) == sizeof(double) && r == 7.0);
}
#elif BUSTER_CASE == 5
int main(void)
{
    short s = 5;
    float f = 2.25f;
    double r = fmax(s, f);
    return !(sizeof(fmax(s, f)) == sizeof(double) && r == 5.0);
}
#elif BUSTER_CASE == 6
int main(void)
{
    double d = 2.5;
    float f = 1.5f;
    double r = fmin(d, f);
    return !(sizeof(fmin(d, f)) == sizeof(double) && r == 1.5);
}
#elif BUSTER_CASE == 7
int main(void)
{
    long double x = 2.5L;
    float s = -1.0f;
    long double r = copysign(x, s);
    return !(sizeof(copysign(x, s)) == sizeof(long double) && r == -2.5L);
}
#elif BUSTER_CASE == 8
int main(void)
{
    float x = 1.5f;
    float s = -2.0f;
    float r = copysign(x, s);
    return !(sizeof(copysign(x, s)) == sizeof(float) && r == -1.5f);
}
#elif BUSTER_CASE == 9
int main(void)
{
    float x = 2.0f;
    float y = 3.0f;
    float r = pow(x, y);
    return !(sizeof(pow(x, y)) == sizeof(float) && r == 8.0f);
}
#elif BUSTER_CASE == 10
int main(void)
{
    int x = 2;
    int y = 3;
    double r = pow(x, y);
    return !(sizeof(pow(x, y)) == sizeof(double) && r == 8.0);
}
#elif BUSTER_CASE == 11
int main(void)
{
    long double x = 2.0L;
    int y = 3;
    long double r = pow(x, y);
    return !(sizeof(pow(x, y)) == sizeof(long double) && r == 8.0L);
}
#elif BUSTER_CASE == 12
int main(void)
{
    float x = 1.5f;
    int n = 2;
    float r = scalbn(x, n);
    return !(sizeof(scalbn(x, n)) == sizeof(float) && r == 6.0f);
}
#elif BUSTER_CASE == 13
int main(void)
{
    int x = 3;
    int n = 2;
    double r = scalbn(x, n);
    return !(sizeof(scalbn(x, n)) == sizeof(double) && r == 12.0);
}
#elif BUSTER_CASE == 14
int main(void)
{
    float x = -2.75f;
    float r = trunc(x);
    return !(sizeof(trunc(x)) == sizeof(float) && r == -2.0f);
}
#elif BUSTER_CASE == 15
int main(void)
{
    long double x = -2.5L;
    long double r = ceil(x);
    return !(sizeof(ceil(x)) == sizeof(long double) && r == -2.0L);
}
#elif BUSTER_CASE == 16
int main(void)
{
    float x = 2.0f;
    double y = 3.0;
    float z = 4.0f;
    double r = fma(x, y, z);
    return !(sizeof(fma(x, y, z)) == sizeof(double) && r == 10.0);
}
#else
#error "BUSTER_CASE must be an integer in 1..16"
#endif
