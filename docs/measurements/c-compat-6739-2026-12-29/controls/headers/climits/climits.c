// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Positive freestanding C17 checks for <limits.h> and <float.h> on Linux x86-64.
// Compile one case at a time with -DBUSTER_CASE=1..16; no library calls.

#if !defined(BUSTER_CASE)
#error "BUSTER_CASE must be defined as 1..16"
#elif BUSTER_CASE < 1 || BUSTER_CASE > 16
#error "BUSTER_CASE must be in 1..16"
#endif

#if BUSTER_CASE >= 1 && BUSTER_CASE <= 6
#include <limits.h>
#elif BUSTER_CASE >= 7 && BUSTER_CASE <= 16
#include <float.h>
#else
#error "BUSTER_CASE must be in 1..16"
#endif

int main(void)
{
#if BUSTER_CASE == 1
    // C17 5.2.4.2.1, x86-64: CHAR_BIT 8; SCHAR_MIN -128; SCHAR_MAX 127; UCHAR_MAX 255.
    const int matches = CHAR_BIT == 8 && SCHAR_MIN == -128 && SCHAR_MAX == 127 && UCHAR_MAX == 255;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 2
    // C17 5.2.4.2.1: plain char is signed (-128..127) by default; MB_LEN_MAX minimum 1.
    const int matches = CHAR_MIN == -128 && CHAR_MAX == 127 &&
                        CHAR_MIN == SCHAR_MIN && CHAR_MAX == SCHAR_MAX &&
                        MB_LEN_MAX >= 1;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 3
    // C17 5.2.4.2.1, x86-64: SHRT_MIN -32768; SHRT_MAX 32767; USHRT_MAX 65535.
    const int matches = SHRT_MIN == -32768 && SHRT_MAX == 32767 && USHRT_MAX == 65535U;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 4
    // C17 5.2.4.2.1, x86-64: INT_MIN -2147483648; INT_MAX 2147483647; UINT_MAX 4294967295.
    const int matches = INT_MIN == (-2147483647 - 1) && INT_MAX == 2147483647 && UINT_MAX == 4294967295U;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 5
    // C17 5.2.4.2.1, LP64: LONG_MIN -9223372036854775808L; LONG_MAX 9223372036854775807L.
    // ULONG_MAX 18446744073709551615UL.
    const int matches = LONG_MIN == (-9223372036854775807L - 1L) &&
                        LONG_MAX == 9223372036854775807L && ULONG_MAX == 18446744073709551615UL;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 6
    // C17 5.2.4.2.1, LP64: LLONG_MIN -9223372036854775808LL; LLONG_MAX 9223372036854775807LL.
    // ULLONG_MAX 18446744073709551615ULL.
    const int matches = LLONG_MIN == (-9223372036854775807LL - 1LL) &&
                        LLONG_MAX == 9223372036854775807LL && ULLONG_MAX == 18446744073709551615ULL;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 7
    // C17 5.2.4.2.2: FLT_RADIX 2 (binary); FLT_EVAL_METHOD 0 (SSE, operand type); DECIMAL_DIG 21 (x87 80-bit).
    // FLT_ROUNDS is not asserted because it need not be a constant expression.
    const int matches = FLT_RADIX == 2 && FLT_EVAL_METHOD == 0 && DECIMAL_DIG == 21;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 8
    // C17 5.2.4.2.2, binary32: MANT_DIG 24, DIG 6, DECIMAL_DIG 9.
    // MIN_EXP -125, MIN_10_EXP -37, MAX_EXP 128, MAX_10_EXP 38.
    const int matches = FLT_MANT_DIG == 24 && FLT_DIG == 6 && FLT_DECIMAL_DIG == 9 &&
                        FLT_MIN_EXP == -125 && FLT_MIN_10_EXP == -37 &&
                        FLT_MAX_EXP == 128 && FLT_MAX_10_EXP == 38;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 9
    // C17 5.2.4.2.2, binary32: MAX 0x1.fffffep+127, MIN 0x1p-126.
    // EPSILON 0x1p-23, TRUE_MIN 0x1p-149; TRUE_MIN is positive and subnormal.
    const int matches = FLT_MAX == 0x1.fffffep+127f && FLT_MIN == 0x1p-126f &&
                        FLT_EPSILON == 0x1p-23f && FLT_TRUE_MIN == 0x1p-149f &&
                        FLT_TRUE_MIN > 0.0f && FLT_TRUE_MIN < FLT_MIN && FLT_MIN < FLT_MAX;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 10
    // C17 5.2.4.2.2, binary64: MANT_DIG 53, DIG 15, DECIMAL_DIG 17.
    // MIN_EXP -1021, MIN_10_EXP -307, MAX_EXP 1024, MAX_10_EXP 308.
    const int matches = DBL_MANT_DIG == 53 && DBL_DIG == 15 && DBL_DECIMAL_DIG == 17 &&
                        DBL_MIN_EXP == -1021 && DBL_MIN_10_EXP == -307 &&
                        DBL_MAX_EXP == 1024 && DBL_MAX_10_EXP == 308;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 11
    // C17 5.2.4.2.2, binary64: MAX 0x1.fffffffffffffp+1023, MIN 0x1p-1022.
    // EPSILON 0x1p-52, TRUE_MIN 0x1p-1074; TRUE_MIN is positive and subnormal.
    const int matches = DBL_MAX == 0x1.fffffffffffffp+1023 && DBL_MIN == 0x1p-1022 &&
                        DBL_EPSILON == 0x1p-52 && DBL_TRUE_MIN == 0x1p-1074 &&
                        DBL_TRUE_MIN > 0.0 && DBL_TRUE_MIN < DBL_MIN && DBL_MIN < DBL_MAX;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 12
    // C17 5.2.4.2.2, x87 80-bit: MANT_DIG 64, DIG 18, DECIMAL_DIG 21.
    // MIN_EXP -16381, MIN_10_EXP -4931, MAX_EXP 16384, MAX_10_EXP 4932.
    const int matches = LDBL_MANT_DIG == 64 && LDBL_DIG == 18 && LDBL_DECIMAL_DIG == 21 &&
                        LDBL_MIN_EXP == -16381 && LDBL_MIN_10_EXP == -4931 &&
                        LDBL_MAX_EXP == 16384 && LDBL_MAX_10_EXP == 4932;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 13
    // C17 5.2.4.2.2, x87 80-bit: MAX 0x1.fffffffffffffffep+16383, MIN 0x1p-16382.
    // EPSILON 0x1p-63, TRUE_MIN 0x1p-16445; TRUE_MIN is positive and subnormal.
    const int matches = LDBL_MAX == 0x1.fffffffffffffffep+16383L && LDBL_MIN == 0x1p-16382L &&
                        LDBL_EPSILON == 0x1p-63L && LDBL_TRUE_MIN == 0x1p-16445L &&
                        LDBL_TRUE_MIN > 0.0L && LDBL_TRUE_MIN < LDBL_MIN && LDBL_MIN < LDBL_MAX;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 14
    // C17 5.2.4.2.2: FLT_HAS_SUBNORM 1, DBL_HAS_SUBNORM 1, LDBL_HAS_SUBNORM 1.
    const int matches = FLT_HAS_SUBNORM == 1 && DBL_HAS_SUBNORM == 1 && LDBL_HAS_SUBNORM == 1;
    return matches ? 0 : 1;
#elif BUSTER_CASE == 15
    // C17 5.2.4.2.2. The maximum finite macros retain their own types.
    return !(_Generic(FLT_MAX, float: 1, default: 0) &&
             _Generic(DBL_MAX, double: 1, default: 0) &&
             _Generic(LDBL_MAX, long double: 1, default: 0));
#elif BUSTER_CASE == 16
    // C17 5.2.4.2.2. The minimum positive macros retain their own types.
    return !(_Generic(FLT_TRUE_MIN, float: 1, default: 0) &&
             _Generic(DBL_TRUE_MIN, double: 1, default: 0) &&
             _Generic(LDBL_TRUE_MIN, long double: 1, default: 0));
#else
#error "BUSTER_CASE must be in 1..16"
#endif
}
