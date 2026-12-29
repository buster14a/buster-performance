// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if BUSTER_CASE == 1
int main(void)
{
    double x = 0x1.8p+1;
    double y = 0x1.4p-1;
    return (x + y == 0x1.dp+1 && x - y == 0x1.3p+1) ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    double a = 0x1.2p+4;
    double b = 0x1.8p-2;
    return (a * b == 0x1.bp+2 && a / b == 0x1.8p+5) ? 0 : 1;
}
#elif BUSTER_CASE == 3
static const double g = 0x1.4p+3 - 0x1p-2;
int main(void)
{
    static const double s = -0x1.4p+3;
    return (g == 0x9.cp0 && s == -0x5p+1) ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    float a = 0x1.8p+1f;
    float b = 0X1.4P-1F;
    return (sizeof(0x1p+0f) == sizeof(float) &&
            sizeof(0X1P+0F) == sizeof(float) &&
            a + b == 0x1.dp+1f) ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    long double a = 0x1.8p+1l;
    long double b = 0X1.4P-1L;
    return (sizeof(0x1p+0l) == sizeof(long double) &&
            sizeof(0X1P+0L) == sizeof(long double) &&
            a + b == 0x1.dp+1L) ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    double a = 0x1p0;
    double b = 0x1.2p+04;
    double c = 0X1.8P-03;
    return (a == 0x1p+0 && b == 0x12p0 &&
            c * 0x1p+3 == 0x1.8p0 && c < a) ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    double a = 0x1.p+2;
    double b = 0x3.p-1;
    return (a == 0x1p+2 && b == 0x1.8p0 &&
            a + b == 0x1.6p+2) ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    double a = 0x.8p+1;
    double b = 0x.4p+2;
    double c = 0x.08p+4;
    return (a == 0x1p0 && b == 0x1p0 && c == 0x1p-1 &&
            a + b + c == 0x1.4p+1) ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    double x = -0x1.8p+1;
    float y = -0x1.8p+1f;
    long double z = -0X1.8P+1L;
    return (x == -0x3p0 && y == -0x3p0f && z == -0x3p0L &&
            -x == 0x3p0) ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    double z = -0x0p+0;
    unsigned char *p = (unsigned char *)&z;
    return (sizeof z == 8 && z == 0x0p0 && p[7] == 0x80) ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    float lo = 0x1p-126f;
    float hi = 0x1.fffffep+127f;
    float ulp = 0x1p+104f;
    return (lo * 0x1p+1f == 0x1p-125f && hi > 0x1p+127f &&
            hi - ulp == 0x1.fffffcp+127f) ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    double hi = 0x1.fffffffffffffp+1023;
    double ulp = 0x1p+971;
    return (hi > 0x1p+1023 && hi - ulp == 0x1.ffffffffffffep+1023 &&
            hi - 0x1p+1023 == 0x1.ffffffffffffep+1022) ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    double lo = 0x1p-1022;
    double eps = 0x1.0000000000001p+0;
    return (lo * 0x1p+1 == 0x1p-1021 && eps > 0x1p0 &&
            eps - 0x1p0 == 0x1p-52) ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    long double x = 0x1.0000000000000002p+0L;
    return (sizeof(long double) == 16 && x - 0x1p0L == 0x1p-63L &&
            0x1p0L + 0x1p-63L == x && x > 0x1p0L) ? 0 : 1;
}
#elif BUSTER_CASE == 15
static const double vals[] = { 0x1p-4, -0x1.8p0, 0x.4p+4 };
int main(void)
{
    return (vals[0] == 0x1p-4 && vals[1] == -0x1.8p0 &&
            vals[2] == 0x1p+2 &&
            vals[0] + vals[1] + vals[2] == 0x1.48p+1) ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    long double lo = 0x1p-16382L;
    long double hi = 0x1p+16383L;
    return (lo * 0x1p+1L == 0x1p-16381L &&
            hi * 0x1p-1L == 0x1p+16382L && hi > lo) ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
