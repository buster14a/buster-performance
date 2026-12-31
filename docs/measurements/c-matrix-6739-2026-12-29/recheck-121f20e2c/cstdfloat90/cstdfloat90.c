/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* C90 <float.h> numeric limits controls; compile with -DBUSTER_CASE=1..16. */
#include <float.h>

#if BUSTER_CASE == 1
#if FLT_RADIX == 2
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return (BUSTER_CASE_OK && FLT_RADIX == 2) ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    enum { ok = FLT_MANT_DIG == 24 && FLT_DIG == 6 && FLT_DIG <= FLT_MANT_DIG };
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    enum { ok = DBL_MANT_DIG == 53 && DBL_DIG == 15 && FLT_DIG < DBL_DIG && DBL_DIG <= DBL_MANT_DIG };
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    enum { ok = LDBL_MANT_DIG == 64 && LDBL_DIG == 18 && DBL_DIG < LDBL_DIG && LDBL_DIG <= LDBL_MANT_DIG };
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    enum { ok = FLT_MIN_EXP == -125 && FLT_MAX_EXP == 128 && FLT_MIN_EXP < 0 && FLT_MAX_EXP > 0 };
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    enum { ok = DBL_MIN_EXP == -1021 && DBL_MAX_EXP == 1024 && FLT_MIN_EXP > DBL_MIN_EXP && FLT_MAX_EXP < DBL_MAX_EXP };
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    enum { ok = LDBL_MIN_EXP == -16381 && LDBL_MAX_EXP == 16384 && DBL_MIN_EXP > LDBL_MIN_EXP && DBL_MAX_EXP < LDBL_MAX_EXP };
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    enum { ok = FLT_MIN_10_EXP == -37 && FLT_MAX_10_EXP == 38 && FLT_MIN_10_EXP < FLT_MAX_10_EXP };
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    enum { ok = DBL_MIN_10_EXP == -307 && DBL_MAX_10_EXP == 308 && FLT_MIN_10_EXP > DBL_MIN_10_EXP && FLT_MAX_10_EXP < DBL_MAX_10_EXP };
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    enum { ok = LDBL_MIN_10_EXP == -4931 && LDBL_MAX_10_EXP == 4932 && DBL_MIN_10_EXP > LDBL_MIN_10_EXP && DBL_MAX_10_EXP < LDBL_MAX_10_EXP };
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int ok = FLT_MAX == 3.40282347e+38F && FLT_MIN == 1.17549435e-38F;
    ok = ok && FLT_EPSILON == 1.19209290e-7F && FLT_MAX > FLT_MIN;
    ok = ok && FLT_MIN > 0.0f && FLT_EPSILON < 1.0f;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int ok = DBL_MAX == 1.7976931348623157e+308 && DBL_MIN == 2.2250738585072014e-308;
    ok = ok && DBL_EPSILON == 2.2204460492503131e-16 && DBL_MAX > FLT_MAX;
    ok = ok && DBL_MIN < FLT_MIN && DBL_EPSILON > 0.0 && DBL_EPSILON < FLT_EPSILON;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int ok = LDBL_MAX == 1.18973149535723176502e+4932L && LDBL_MIN == 3.36210314311209350626e-4932L;
    ok = ok && LDBL_EPSILON == 1.08420217248550443401e-19L && LDBL_MAX > DBL_MAX;
    ok = ok && LDBL_MIN < DBL_MIN && LDBL_EPSILON < DBL_EPSILON;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile float one = 1.0f;
    volatile float eps = FLT_EPSILON;
    volatile float up, half;
    up = one + eps;
    half = one + eps / 2.0f;
    return (up > one && half == one) ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile double one = 1.0;
    volatile double eps = DBL_EPSILON;
    volatile double up, half;
    up = one + eps;
    half = one + eps / 2.0;
    return (up > one && half == one) ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile long double one = 1.0L;
    volatile long double eps = LDBL_EPSILON;
    volatile long double up, half;
    up = one + eps;
    half = one + eps / 2.0L;
    return (up > one && half == one) ? 0 : 1;
}
#else
#error BUSTER_CASE must be 1 to 16
#endif
