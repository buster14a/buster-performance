// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Standalone C99 complex arithmetic controls for #6739, selected by -DBUSTER_CASE=1..16.

#include <complex.h>

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to an integer from 1 to 16"
#elif BUSTER_CASE == 1
int main(void)
{
    _Complex double z = 1.0 + 2.0 * I;
    _Complex double w = -3.5 - 0.25 * I;
    int ok = creal(z) == 1.0 && cimag(z) == 2.0;
    ok = ok && creal(w) == -3.5 && cimag(w) == -0.25;
    return !ok;
}
#elif BUSTER_CASE == 2
int main(void)
{
    _Complex float z = 0.5f + 1.5f * I;
    _Complex float w = -2.25f + 0.125f * I;
    int ok = creal(z) == 0.5f && cimag(z) == 1.5f;
    ok = ok && creal(w) == -2.25f && cimag(w) == 0.125f;
    return !ok;
}
#elif BUSTER_CASE == 3
int main(void)
{
    _Complex double a = 1.5 + 2.0 * I;
    _Complex double b = -0.5 + 0.25 * I;
    _Complex double z = a + b;
    _Complex double r = z + 0.75;
    return !(creal(z) == 1.0 && cimag(z) == 2.25 && creal(r) == 1.75 && cimag(r) == 2.25);
}
#elif BUSTER_CASE == 4
int main(void)
{
    _Complex float a = 1.5f + 2.0f * I;
    _Complex float b = -0.5f + 0.25f * I;
    _Complex float z = a + b;
    _Complex float r = 0.75f + z;
    return !(creal(z) == 1.0f && cimag(z) == 2.25f && creal(r) == 1.75f && cimag(r) == 2.25f);
}
#elif BUSTER_CASE == 5
int main(void)
{
    _Complex double a = 1.5 + 0.5 * I;
    _Complex double b = 2.0 - 1.0 * I;
    _Complex double z = a * b;
    return !(creal(z) == 3.5 && cimag(z) == -0.5);
}
#elif BUSTER_CASE == 6
int main(void)
{
    _Complex float a = 1.5f + 0.5f * I;
    _Complex float b = 2.0f - 1.0f * I;
    _Complex float z = a * b;
    return !(creal(z) == 3.5f && cimag(z) == -0.5f);
}
#elif BUSTER_CASE == 7
int main(void)
{
    _Complex double a = 3.0 + 5.0 * I;
    _Complex double b = 1.0 + 1.0 * I;
    _Complex double z = a / b;
    return !(creal(z) == 4.0 && cimag(z) == 1.0);
}
#elif BUSTER_CASE == 8
int main(void)
{
    _Complex float a = 3.0f + 5.0f * I;
    _Complex float b = 1.0f + 1.0f * I;
    _Complex float z = a / b;
    return !(creal(z) == 4.0f && cimag(z) == 1.0f);
}
#elif BUSTER_CASE == 9
int main(void)
{
    _Complex double z = 1.5 - 2.25 * I;
    _Complex double p = +z;
    _Complex double n = -z;
    return !(creal(p) == 1.5 && cimag(p) == -2.25 && creal(n) == -1.5 && cimag(n) == 2.25);
}
#elif BUSTER_CASE == 10
int main(void)
{
    _Complex float z = 1.5f - 2.25f * I;
    _Complex float p = +z;
    _Complex float n = -z;
    return !(creal(p) == 1.5f && cimag(p) == -2.25f && creal(n) == -1.5f && cimag(n) == 2.25f);
}
#elif BUSTER_CASE == 11
int main(void)
{
    _Complex double d = 1.25 + 2.5 * I;
    _Complex float f = d;
    _Complex double back = f;
    int ok = creal(f) == 1.25 && cimag(f) == 2.5;
    ok = ok && back == d && creal(back) == 1.25 && cimag(back) == 2.5;
    return !ok;
}
#elif BUSTER_CASE == 12
int main(void)
{
    _Complex double z = (_Complex double)2.5;
    _Complex double w = 4;
    _Complex float f = 3.0f + 0.5f * I;
    double r = (double)f;
    int ok = creal(z) == 2.5 && cimag(z) == 0.0 && creal(w) == 4.0;
    ok = ok && cimag(w) == 0.0 && r == 3.0;
    return !ok;
}
#elif BUSTER_CASE == 13
int main(void)
{
    _Complex double a = 1.5 - 2.0 * I;
    _Complex double b = 1.5 + 2.0 * I;
    _Complex float f = 1.5f - 2.0f * I;
    int ok = a == f && a != b && a != (-1.5 - 2.0 * I) && !(a == b);
    ok = ok && a == (1.5 - 2.0 * I) && (2.0 + 0.0 * I) == 2.0;
    ok = ok && !(b == 1.5);
    return !ok;
}
#elif BUSTER_CASE == 14
static _Complex double mix_double(_Complex double a, _Complex double b, _Complex double c)
{
    return a * b + c;
}
int main(void)
{
    _Complex double z = mix_double(1.0 + 0.5 * I, 2.0 - 1.0 * I, -0.25 + 0.5 * I);
    return !(creal(z) == 2.25 && cimag(z) == 0.5);
}
#elif BUSTER_CASE == 15
static _Complex float swap_float(_Complex float z)
{
    return -cimag(z) + creal(z) * I;
}
int main(void)
{
    _Complex float z = swap_float(-1.5f + 2.25f * I);
    return !(creal(z) == -2.25f && cimag(z) == -1.5f);
}
#elif BUSTER_CASE == 16
int main(void)
{
    _Complex double d = 4.0 + 2.0 * I;
    _Complex float f = 1.0f + 0.5f * I;
    _Complex double z = d - f;
    return !(creal(z) == 3.0 && cimag(z) == 1.5);
}
#else
#error "BUSTER_CASE must be an integer from 1 to 16"
#endif
