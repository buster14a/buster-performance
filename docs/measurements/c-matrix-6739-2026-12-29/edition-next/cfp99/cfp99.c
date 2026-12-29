// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Standalone C99 hexadecimal floating-point controls: -DBUSTER_CASE=1..16 on Linux x86-64 LP64, round-to-nearest.

#if BUSTER_CASE == 1
int main(void)
{
    const double a = 0x1p0;
    const double b = 0x1.8p1;
    const double c = 0X.8P+1;
    const double d = 0x1.P-2;
    const double e = 0xAp+0;
    return !(a == 1.0 && b == 3.0 && c == 1.0 && d == 0.25 && e == 10.0);
}
#elif BUSTER_CASE == 2
int main(void)
{
    const long double a = 0x1.23456789ABCDEFP0L;
    const long double b = (long double)0x123456789abcdefULL * 0x1p-56L;
    const long double c = 0x1.0123456789abcdeP0L;
    const long double d = (long double)0x10123456789abcdeULL * 0x1p-60L;
    return !(a == b && c == d && 0x1ep0 == 30.0 && 0x1E.p+0 == 30.0);
}
#elif BUSTER_CASE == 3
int main(void)
{
    const double up = 0x1p+1000;
    const double down = 0x1P-1000;
    const double a = 0x1p+0003;
    const double b = 0x1P-0002;
    return !(up * down == 1.0 && a == 8.0 && b == 0.25 && 0x1p0 == 1.0);
}
#elif BUSTER_CASE == 4
int main(void)
{
    const float f = 0x1.8p1f;
    const double d = 0x1.8p1;
    const long double l = 0x1.8p1L;
    return !(f == 3.0f && d == 3.0 && l == 3.0L &&
             sizeof(0x1p0F) == sizeof(float) && sizeof(0x1p0) == sizeof(double) &&
             sizeof(0x1p0l) == sizeof(long double));
}
#elif BUSTER_CASE == 5
int main(void)
{
    const double min = 0x1p-1074;
    const double two = 0x1p-1073;
    const double three = 0x1.8p-1073;
    return !(min > 0.0 && min + min == two && two + min == three &&
             0x1.4p-1072 == 5.0 * min);
}
#elif BUSTER_CASE == 6
int main(void)
{
    const float min = 0x1p-149f;
    const float two = 0x1p-148f;
    const float three = 0x1.8p-148f;
    return !(min > 0.0f && min + min == two && two + min == three &&
             (double)min == 0x1p-149 && 0x1.4p-147f == 5.0f * min);
}
#elif BUSTER_CASE == 7
int main(void)
{
    const long double min = 0x1p-16445L;
    const long double two = 0x1p-16444L;
    const long double three = 0x1.8p-16444L;
    return !(min > 0.0L && min + min == two && two + min == three &&
             min * 0x1p+16382L == 0x1p-63L && 0x1.4p-16443L == 5.0L * min);
}
#elif BUSTER_CASE == 8
#include <math.h>
int main(void)
{
    const double d = -0x0p0;
    const float f = -0x0.0p0f;
    const long double l = -0x0p+0L;
    return !(d == 0.0 && f == 0.0f && l == 0.0L && signbit(d) && signbit(f) && signbit(l) &&
             !signbit(-d) && !signbit(-f) && !signbit(-l));
}
#elif BUSTER_CASE == 9
int main(void)
{
    static const double a = -0x1.8p+2;
    static const float f = -0x1p-149f;
    static const long double l = -0x1p-16445L;
    return !(-a == 0x1.8p+2 && -f == 0x1p-149f && -l == 0x1p-16445L &&
             -(-a) == -0x1.8p+2 && a == -6.0 && f < 0.0f && l < 0.0L);
}
#elif BUSTER_CASE == 10
int main(void)
{
    const double a = 0x1.8p+2;
    const double b = 0x1.4p+1;
    const double c = 0x1.1p+3;
    return !(a + b == c && c - b == a && a * 0x1.8p-1 == 0x1.2p+2 &&
             a / 0x1.8p+1 == 0x1p+1 && b * b == 0x1.9p+2);
}
#elif BUSTER_CASE == 11
int main(void)
{
    const float f = 0x1.8p+1f;
    const double d = 0x1.8p+2;
    const long double l = 0x1.4p+3L;
    const double sum = f + d;
    return !(sum == 0x1.8p+2 + 0x1.8p+1 && sum + l == 0x1.3p+4L && sizeof(f + d) == sizeof(double) &&
             sizeof(sum + l) == sizeof(long double) && sizeof(f + f) == sizeof(float));
}
#elif BUSTER_CASE == 12
int main(void)
{
    const float normal = 0x1.000002p-126f;
    const double widened = (double)normal;
    const double mid = 0x1.000001p0;
    return !(widened == 0x1.000002p-126 && (float)mid == 1.0f &&
             (float)0x1.000002p0 == 0x1.000002p0f &&
             (double)0x1.000002p0f == 0x1.000002p0);
}
#elif BUSTER_CASE == 13
int main(void)
{
    const long double wide = 0x1.00000000000001p0L;
    const double rounded = (double)wide;
    const long double exact = (long double)0x1.0000000000001p0;
    return !(wide > 1.0L && wide - 1.0L == 0x1p-56L && rounded == 1.0 &&
             exact == 0x1.0000000000001p0L && (long double)0x1p-1074 == 0x1p-1074L);
}
#elif BUSTER_CASE == 14
int main(void)
{
    const double a = 0x1.fep7;
    const float b = 0x1.8p-3f;
    return !((int)a == 255 && (unsigned char)a == 255 && (int)(-0x1.8p2) == -6 &&
             (long long)0x1p40 == 1099511627776LL &&
             (long double)0x123456789abcdefULL == 0x1.23456789abcdefp56L &&
             (double)255 == a && (float)3 / 16.0f == b);
}
#elif BUSTER_CASE == 15
int main(void)
{
    const long double tie_even = 0x1.0000000000000001p0L;
    const long double next = 0x1.0000000000000002p0L;
    const long double tie_odd = 0x1.0000000000000003p0L;
    return !(tie_even == 1.0L && next > 1.0L && next - 1.0L == 0x1p-63L &&
             tie_odd == 0x1.0000000000000004p0L);
}
#elif BUSTER_CASE == 16
#include <math.h>
int main(void)
{
    const double pz = 0x0p0;
    const double nz = -pz;
    return !(nz == 0.0 && !signbit(pz) && signbit(nz) && !signbit(-nz) && signbit(nz - pz) &&
             signbit(nz * 0x1p0) && signbit(nz / 0x1p0) && !signbit(nz + pz) && !signbit(nz - nz));
}
#else
#error "define BUSTER_CASE to an integer from 1 to 16"
#endif
