// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplemental ISO C11 floating constant and <float.h> controls for #6739.
// Build with -DBUSTER_CASE=1..16; each independent case returns 0 on success.

#include <float.h>

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to 1..16"
#elif BUSTER_CASE == 1
int main(void)
{
    return !(
        _Generic(0x1p0f, float: 1, default: 0) && _Generic(0x1p0, double: 1, default: 0) &&
        _Generic(0x1p0L, long double: 1, default: 0) &&
        0x.8p+1f == 1.0f && 0X1.8P-1 == 0.75 && -0x1p2L == -4.0L);
}
#elif BUSTER_CASE == 2
int main(void)
{
    return !(
        0x1.fffffep0f == 2.0f - 0x1p-23f && 0x1.fffffffffffffp0 == 2.0 - 0x1p-52 &&
        0x1.fffffffffffffffep0L == 2.0L - 0x1p-63L &&
        0x1.8p-2 == 0.375 && 0x1p+10L == 1024.0L);
}
#elif BUSTER_CASE == 3
int main(void)
{
    return !(
        0x1p-126f == FLT_MIN && 0x1.fffffcp-127f == 0x0.fffffep-126f &&
        0x1.fffffcp-127f == FLT_MIN - FLT_TRUE_MIN && 0x1p-149f == FLT_TRUE_MIN &&
        FLT_TRUE_MIN > 0.0f && FLT_TRUE_MIN < FLT_MIN && FLT_HAS_SUBNORM == 1);
}
#elif BUSTER_CASE == 4
int main(void)
{
    return !(
        0x1p-1022 == DBL_MIN && 0x1.ffffffffffffep-1023 == 0x0.fffffffffffffp-1022 &&
        0x1.ffffffffffffep-1023 == DBL_MIN - DBL_TRUE_MIN && 0x1p-1074 == DBL_TRUE_MIN &&
        DBL_TRUE_MIN > 0.0 && DBL_TRUE_MIN < DBL_MIN && DBL_HAS_SUBNORM == 1);
}
#elif BUSTER_CASE == 5
int main(void)
{
    return !(
        0x1p-16382L == LDBL_MIN &&
        0x0.fffffffffffffffep-16382L == LDBL_MIN - LDBL_TRUE_MIN &&
        0x1p-16445L == LDBL_TRUE_MIN && LDBL_TRUE_MIN > 0.0L && LDBL_TRUE_MIN < LDBL_MIN &&
        LDBL_HAS_SUBNORM == 1);
}
#elif BUSTER_CASE == 6
int main(void)
{
    return !(
        0x1.fffffep127f == FLT_MAX && 0x1.fffffffffffffp1023 == DBL_MAX &&
        0x1.fffffffffffffffep16383L == LDBL_MAX &&
        0x1p-23f == FLT_EPSILON && 0x1p-52 == DBL_EPSILON && 0x1p-63L == LDBL_EPSILON);
}
#elif BUSTER_CASE == 7
int main(void)
{
    return !(
        0x1.000001p0f == 0x1p0f && 0x1.000003p0f == 0x1.000004p0f &&
        0x1.0000018p0f == 0x1.000002p0f && 0x1.fffffep-127f == FLT_MIN);
}
#elif BUSTER_CASE == 8
int main(void)
{
    return !(
        0x1.00000000000008p0 == 0x1p0 && 0x1.00000000000018p0 == 0x1.0000000000002p0 &&
        0x1.0000000000000801p0 == 0x1.0000000000001p0 &&
        0x1.fffffffffffffp-1023 == DBL_MIN);
}
#elif BUSTER_CASE == 9
int main(void)
{
    return !(
        0x1.0000000000000001p0L == 0x1p0L &&
        0x1.0000000000000003p0L == 0x1.0000000000000004p0L &&
        0x1.000000000000000101p0L == 0x1.0000000000000002p0L &&
        0x1.fffffffffffffffep-16383L == LDBL_MIN);
}
#elif BUSTER_CASE == 10
int main(void)
{
    return !(
        FLT_RADIX == 2 && FLT_MANT_DIG == 24 && DBL_MANT_DIG == 53 && LDBL_MANT_DIG == 64 &&
        FLT_DIG == 6 && DBL_DIG == 15 && LDBL_DIG == 18 &&
        FLT_DECIMAL_DIG == 9 && DBL_DECIMAL_DIG == 17 && LDBL_DECIMAL_DIG == 21 &&
        DECIMAL_DIG == 21);
}
#elif BUSTER_CASE == 11
int main(void)
{
    return !(
        FLT_MIN_EXP == -125 && FLT_MAX_EXP == 128 && DBL_MIN_EXP == -1021 && DBL_MAX_EXP == 1024 &&
        LDBL_MIN_EXP == -16381 && LDBL_MAX_EXP == 16384 &&
        FLT_MIN_10_EXP == -37 && FLT_MAX_10_EXP == 38 && DBL_MIN_10_EXP == -307 && DBL_MAX_10_EXP == 308 &&
        LDBL_MIN_10_EXP == -4931 && LDBL_MAX_10_EXP == 4932);
}
#elif BUSTER_CASE == 12
int main(void)
{
    return !(
        FLT_ROUNDS == 1 && FLT_EVAL_METHOD == 0 &&
        sizeof(float) == 4 && sizeof(double) == 8 && sizeof(long double) == 16);
}
#elif BUSTER_CASE == 13
#include <math.h>
int main(void)
{
    return !(
        _Generic((float_t)0, float: 1, default: 0) && _Generic((double_t)0, double: 1, default: 0) &&
        HUGE_VALF > 0.0f && HUGE_VAL > 0.0 && HUGE_VALL > 0.0L && isinf(INFINITY) && isnan(NAN) &&
        isfinite(0x1p0) && isnormal(0x1p-126f) && fpclassify(0x1p-149f) == FP_SUBNORMAL &&
        fpclassify(-0.0) == FP_ZERO && fpclassify(INFINITY) == FP_INFINITE && fpclassify(NAN) == FP_NAN &&
        signbit(-0x1p0) && !signbit(0x1p0));
}
#elif BUSTER_CASE == 14
int main(void)
{
    return !(
        _Generic(0x1p0f + 0x1p0f, float: 1, default: 0) &&
        _Generic(0x1p0f + 0x1p0, double: 1, default: 0) &&
        _Generic(0x1p0 + 0x1p0L, long double: 1, default: 0) &&
        _Generic(0x1p0f + 0x1p0L, long double: 1, default: 0) &&
        _Generic(1 + 0x1p0f, float: 1, default: 0) &&
        _Generic(1 + 0x1p0, double: 1, default: 0) &&
        _Generic(1 + 0x1p0L, long double: 1, default: 0));
}
#elif BUSTER_CASE == 15
int main(void)
{
    return !(
        (double)0x1p-149f == 0x1p-149 && (float)0x1p-149 == 0x1p-149f &&
        (long double)0x1p-1074 == 0x1p-1074L &&
        (double)0x1p0f + 0x1p-1 == 1.5 &&
        1 + 0x1p1f == 3.0f && 1U + 0x1p1L == 3.0L);
}
#elif BUSTER_CASE == 16
int main(void)
{
    return !(
        _Generic(1.0F, float: 1, default: 0) && _Generic(1.0, double: 1, default: 0) &&
        _Generic(1.0L, long double: 1, default: 0) &&
        0.5f == 0x1p-1f && 0.5 == 0x1p-1 && 0.5L == 0x1p-1L &&
        1.5f == 0x1.8p0f && -2.5L == -0x1.4p1L &&
        1e0f == 1.0f && 2.5e-1L == 0.25L);
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
