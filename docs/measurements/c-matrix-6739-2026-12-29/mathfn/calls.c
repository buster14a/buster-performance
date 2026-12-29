// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// Select an ordinary call, a type check or a static initializer.
// Keep numerical inputs exactly representable and within the function domain.

#if BUSTER_CASE == 1
#define EXPR __builtin_acos(ARG(x, (double)1))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)1;
#elif BUSTER_CASE == 2
#define EXPR __builtin_acosf(ARG(x, (float)1))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)1;
#elif BUSTER_CASE == 3
#define EXPR __builtin_acosl(ARG(x, (long double)1))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)1;
#elif BUSTER_CASE == 4
#define EXPR __builtin_acosh(ARG(x, (double)1))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)1;
#elif BUSTER_CASE == 5
#define EXPR __builtin_acoshf(ARG(x, (float)1))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)1;
#elif BUSTER_CASE == 6
#define EXPR __builtin_acoshl(ARG(x, (long double)1))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)1;
#elif BUSTER_CASE == 7
#define EXPR __builtin_asin(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 8
#define EXPR __builtin_asinf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 9
#define EXPR __builtin_asinl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 10
#define EXPR __builtin_asinh(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 11
#define EXPR __builtin_asinhf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 12
#define EXPR __builtin_asinhl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 13
#define EXPR __builtin_atan(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 14
#define EXPR __builtin_atanf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 15
#define EXPR __builtin_atanl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 16
#define EXPR __builtin_atan2(ARG(x, (double)0), ARG(y, (double)1))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
static volatile double y = (double)1;
#elif BUSTER_CASE == 17
#define EXPR __builtin_atan2f(ARG(x, (float)0), ARG(y, (float)1))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
static volatile float y = (float)1;
#elif BUSTER_CASE == 18
#define EXPR __builtin_atan2l(ARG(x, (long double)0), ARG(y, (long double)1))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
static volatile long double y = (long double)1;
#elif BUSTER_CASE == 19
#define EXPR __builtin_atanh(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 20
#define EXPR __builtin_atanhf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 21
#define EXPR __builtin_atanhl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 22
#define EXPR __builtin_cbrt(ARG(x, (double)8))
#define RESULT double
#define VALID (answer == (double)2)
static volatile double x = (double)8;
#elif BUSTER_CASE == 23
#define EXPR __builtin_cbrtf(ARG(x, (float)8))
#define RESULT float
#define VALID (answer == (float)2)
static volatile float x = (float)8;
#elif BUSTER_CASE == 24
#define EXPR __builtin_cbrtl(ARG(x, (long double)8))
#define RESULT long double
#define VALID (answer == (long double)2)
static volatile long double x = (long double)8;
#elif BUSTER_CASE == 25
#define EXPR __builtin_ceil(ARG(x, (double)-2.25))
#define RESULT double
#define VALID (answer == (double)-2)
static volatile double x = (double)-2.25;
#elif BUSTER_CASE == 26
#define EXPR __builtin_ceilf(ARG(x, (float)-2.25))
#define RESULT float
#define VALID (answer == (float)-2)
static volatile float x = (float)-2.25;
#elif BUSTER_CASE == 27
#define EXPR __builtin_ceill(ARG(x, (long double)-2.25))
#define RESULT long double
#define VALID (answer == (long double)-2)
static volatile long double x = (long double)-2.25;
#elif BUSTER_CASE == 28
#define EXPR __builtin_copysign(ARG(x, (double)2), ARG(y, (double)-1))
#define RESULT double
#define VALID (answer == (double)-2)
static volatile double x = (double)2;
static volatile double y = (double)-1;
#elif BUSTER_CASE == 29
#define EXPR __builtin_copysignf(ARG(x, (float)2), ARG(y, (float)-1))
#define RESULT float
#define VALID (answer == (float)-2)
static volatile float x = (float)2;
static volatile float y = (float)-1;
#elif BUSTER_CASE == 30
#define EXPR __builtin_copysignl(ARG(x, (long double)2), ARG(y, (long double)-1))
#define RESULT long double
#define VALID (answer == (long double)-2)
static volatile long double x = (long double)2;
static volatile long double y = (long double)-1;
#elif BUSTER_CASE == 31
#define EXPR __builtin_cos(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)1)
static volatile double x = (double)0;
#elif BUSTER_CASE == 32
#define EXPR __builtin_cosf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)1)
static volatile float x = (float)0;
#elif BUSTER_CASE == 33
#define EXPR __builtin_cosl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)1)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 34
#define EXPR __builtin_cosh(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)1)
static volatile double x = (double)0;
#elif BUSTER_CASE == 35
#define EXPR __builtin_coshf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)1)
static volatile float x = (float)0;
#elif BUSTER_CASE == 36
#define EXPR __builtin_coshl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)1)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 37
#define EXPR __builtin_erf(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 38
#define EXPR __builtin_erff(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 39
#define EXPR __builtin_erfl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 40
#define EXPR __builtin_erfc(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)1)
static volatile double x = (double)0;
#elif BUSTER_CASE == 41
#define EXPR __builtin_erfcf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)1)
static volatile float x = (float)0;
#elif BUSTER_CASE == 42
#define EXPR __builtin_erfcl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)1)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 43
#define EXPR __builtin_exp(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)1)
static volatile double x = (double)0;
#elif BUSTER_CASE == 44
#define EXPR __builtin_expf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)1)
static volatile float x = (float)0;
#elif BUSTER_CASE == 45
#define EXPR __builtin_expl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)1)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 46
#define EXPR __builtin_exp2(ARG(x, (double)3))
#define RESULT double
#define VALID (answer == (double)8)
static volatile double x = (double)3;
#elif BUSTER_CASE == 47
#define EXPR __builtin_exp2f(ARG(x, (float)3))
#define RESULT float
#define VALID (answer == (float)8)
static volatile float x = (float)3;
#elif BUSTER_CASE == 48
#define EXPR __builtin_exp2l(ARG(x, (long double)3))
#define RESULT long double
#define VALID (answer == (long double)8)
static volatile long double x = (long double)3;
#elif BUSTER_CASE == 49
#define EXPR __builtin_expm1(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 50
#define EXPR __builtin_expm1f(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 51
#define EXPR __builtin_expm1l(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 52
#define EXPR __builtin_fabs(ARG(x, (double)-2.25))
#define RESULT double
#define VALID (answer == (double)2.25)
static volatile double x = (double)-2.25;
#elif BUSTER_CASE == 53
#define EXPR __builtin_fabsf(ARG(x, (float)-2.25))
#define RESULT float
#define VALID (answer == (float)2.25)
static volatile float x = (float)-2.25;
#elif BUSTER_CASE == 54
#define EXPR __builtin_fabsl(ARG(x, (long double)-2.25))
#define RESULT long double
#define VALID (answer == (long double)2.25)
static volatile long double x = (long double)-2.25;
#elif BUSTER_CASE == 55
#define EXPR __builtin_fdim(ARG(x, (double)5), ARG(y, (double)2))
#define RESULT double
#define VALID (answer == (double)3)
static volatile double x = (double)5;
static volatile double y = (double)2;
#elif BUSTER_CASE == 56
#define EXPR __builtin_fdimf(ARG(x, (float)5), ARG(y, (float)2))
#define RESULT float
#define VALID (answer == (float)3)
static volatile float x = (float)5;
static volatile float y = (float)2;
#elif BUSTER_CASE == 57
#define EXPR __builtin_fdiml(ARG(x, (long double)5), ARG(y, (long double)2))
#define RESULT long double
#define VALID (answer == (long double)3)
static volatile long double x = (long double)5;
static volatile long double y = (long double)2;
#elif BUSTER_CASE == 58
#define EXPR __builtin_floor(ARG(x, (double)-2.25))
#define RESULT double
#define VALID (answer == (double)-3)
static volatile double x = (double)-2.25;
#elif BUSTER_CASE == 59
#define EXPR __builtin_floorf(ARG(x, (float)-2.25))
#define RESULT float
#define VALID (answer == (float)-3)
static volatile float x = (float)-2.25;
#elif BUSTER_CASE == 60
#define EXPR __builtin_floorl(ARG(x, (long double)-2.25))
#define RESULT long double
#define VALID (answer == (long double)-3)
static volatile long double x = (long double)-2.25;
#elif BUSTER_CASE == 61
#define EXPR __builtin_fma(ARG(x, (double)1.5), ARG(y, (double)2), ARG(z, (double)-1))
#define RESULT double
#define VALID (answer == (double)2)
static volatile double x = (double)1.5;
static volatile double y = (double)2;
static volatile double z = (double)-1;
#elif BUSTER_CASE == 62
#define EXPR __builtin_fmaf(ARG(x, (float)1.5), ARG(y, (float)2), ARG(z, (float)-1))
#define RESULT float
#define VALID (answer == (float)2)
static volatile float x = (float)1.5;
static volatile float y = (float)2;
static volatile float z = (float)-1;
#elif BUSTER_CASE == 63
#define EXPR __builtin_fmal(ARG(x, (long double)1.5), ARG(y, (long double)2), ARG(z, (long double)-1))
#define RESULT long double
#define VALID (answer == (long double)2)
static volatile long double x = (long double)1.5;
static volatile long double y = (long double)2;
static volatile long double z = (long double)-1;
#elif BUSTER_CASE == 64
#define EXPR __builtin_fmax(ARG(x, (double)3), ARG(y, (double)-2))
#define RESULT double
#define VALID (answer == (double)3)
static volatile double x = (double)3;
static volatile double y = (double)-2;
#elif BUSTER_CASE == 65
#define EXPR __builtin_fmaxf(ARG(x, (float)3), ARG(y, (float)-2))
#define RESULT float
#define VALID (answer == (float)3)
static volatile float x = (float)3;
static volatile float y = (float)-2;
#elif BUSTER_CASE == 66
#define EXPR __builtin_fmaxl(ARG(x, (long double)3), ARG(y, (long double)-2))
#define RESULT long double
#define VALID (answer == (long double)3)
static volatile long double x = (long double)3;
static volatile long double y = (long double)-2;
#elif BUSTER_CASE == 67
#define EXPR __builtin_fmaximum_num(ARG(x, (double)3), ARG(y, (double)-2))
#define RESULT double
#define VALID (answer == (double)3)
static volatile double x = (double)3;
static volatile double y = (double)-2;
#elif BUSTER_CASE == 68
#define EXPR __builtin_fmaximum_numf(ARG(x, (float)3), ARG(y, (float)-2))
#define RESULT float
#define VALID (answer == (float)3)
static volatile float x = (float)3;
static volatile float y = (float)-2;
#elif BUSTER_CASE == 69
#define EXPR __builtin_fmaximum_numl(ARG(x, (long double)3), ARG(y, (long double)-2))
#define RESULT long double
#define VALID (answer == (long double)3)
static volatile long double x = (long double)3;
static volatile long double y = (long double)-2;
#elif BUSTER_CASE == 70
#define EXPR __builtin_fmin(ARG(x, (double)3), ARG(y, (double)-2))
#define RESULT double
#define VALID (answer == (double)-2)
static volatile double x = (double)3;
static volatile double y = (double)-2;
#elif BUSTER_CASE == 71
#define EXPR __builtin_fminf(ARG(x, (float)3), ARG(y, (float)-2))
#define RESULT float
#define VALID (answer == (float)-2)
static volatile float x = (float)3;
static volatile float y = (float)-2;
#elif BUSTER_CASE == 72
#define EXPR __builtin_fminl(ARG(x, (long double)3), ARG(y, (long double)-2))
#define RESULT long double
#define VALID (answer == (long double)-2)
static volatile long double x = (long double)3;
static volatile long double y = (long double)-2;
#elif BUSTER_CASE == 73
#define EXPR __builtin_fminimum_num(ARG(x, (double)3), ARG(y, (double)-2))
#define RESULT double
#define VALID (answer == (double)-2)
static volatile double x = (double)3;
static volatile double y = (double)-2;
#elif BUSTER_CASE == 74
#define EXPR __builtin_fminimum_numf(ARG(x, (float)3), ARG(y, (float)-2))
#define RESULT float
#define VALID (answer == (float)-2)
static volatile float x = (float)3;
static volatile float y = (float)-2;
#elif BUSTER_CASE == 75
#define EXPR __builtin_fminimum_numl(ARG(x, (long double)3), ARG(y, (long double)-2))
#define RESULT long double
#define VALID (answer == (long double)-2)
static volatile long double x = (long double)3;
static volatile long double y = (long double)-2;
#elif BUSTER_CASE == 76
#define EXPR __builtin_fmod(ARG(x, (double)7), ARG(y, (double)2))
#define RESULT double
#define VALID (answer == (double)1)
static volatile double x = (double)7;
static volatile double y = (double)2;
#elif BUSTER_CASE == 77
#define EXPR __builtin_fmodf(ARG(x, (float)7), ARG(y, (float)2))
#define RESULT float
#define VALID (answer == (float)1)
static volatile float x = (float)7;
static volatile float y = (float)2;
#elif BUSTER_CASE == 78
#define EXPR __builtin_fmodl(ARG(x, (long double)7), ARG(y, (long double)2))
#define RESULT long double
#define VALID (answer == (long double)1)
static volatile long double x = (long double)7;
static volatile long double y = (long double)2;
#elif BUSTER_CASE == 79
#define EXPR __builtin_frexp(ARG(x, (double)6), &y)
#define RESULT double
#define VALID (answer == (double)0.75 && y == 3)
static volatile double x = (double)6;
static int y;
#elif BUSTER_CASE == 80
#define EXPR __builtin_frexpf(ARG(x, (float)6), &y)
#define RESULT float
#define VALID (answer == (float)0.75 && y == 3)
static volatile float x = (float)6;
static int y;
#elif BUSTER_CASE == 81
#define EXPR __builtin_frexpl(ARG(x, (long double)6), &y)
#define RESULT long double
#define VALID (answer == (long double)0.75 && y == 3)
static volatile long double x = (long double)6;
static int y;
#elif BUSTER_CASE == 82
#define EXPR __builtin_hypot(ARG(x, (double)3), ARG(y, (double)4))
#define RESULT double
#define VALID (answer == (double)5)
static volatile double x = (double)3;
static volatile double y = (double)4;
#elif BUSTER_CASE == 83
#define EXPR __builtin_hypotf(ARG(x, (float)3), ARG(y, (float)4))
#define RESULT float
#define VALID (answer == (float)5)
static volatile float x = (float)3;
static volatile float y = (float)4;
#elif BUSTER_CASE == 84
#define EXPR __builtin_hypotl(ARG(x, (long double)3), ARG(y, (long double)4))
#define RESULT long double
#define VALID (answer == (long double)5)
static volatile long double x = (long double)3;
static volatile long double y = (long double)4;
#elif BUSTER_CASE == 85
#define EXPR __builtin_ilogb(ARG(x, (double)16))
#define RESULT int
#define VALID (answer == (int)4)
static volatile double x = (double)16;
#elif BUSTER_CASE == 86
#define EXPR __builtin_ilogbf(ARG(x, (float)16))
#define RESULT int
#define VALID (answer == (int)4)
static volatile float x = (float)16;
#elif BUSTER_CASE == 87
#define EXPR __builtin_ilogbl(ARG(x, (long double)16))
#define RESULT int
#define VALID (answer == (int)4)
static volatile long double x = (long double)16;
#elif BUSTER_CASE == 88
#define EXPR __builtin_ldexp(ARG(x, (double)1.5), ARG(y, (int)2))
#define RESULT double
#define VALID (answer == (double)6)
static volatile double x = (double)1.5;
static volatile int y = (int)2;
#elif BUSTER_CASE == 89
#define EXPR __builtin_ldexpf(ARG(x, (float)1.5), ARG(y, (int)2))
#define RESULT float
#define VALID (answer == (float)6)
static volatile float x = (float)1.5;
static volatile int y = (int)2;
#elif BUSTER_CASE == 90
#define EXPR __builtin_ldexpl(ARG(x, (long double)1.5), ARG(y, (int)2))
#define RESULT long double
#define VALID (answer == (long double)6)
static volatile long double x = (long double)1.5;
static volatile int y = (int)2;
#elif BUSTER_CASE == 91
#define EXPR __builtin_lgamma(ARG(x, (double)1))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)1;
#elif BUSTER_CASE == 92
#define EXPR __builtin_lgammaf(ARG(x, (float)1))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)1;
#elif BUSTER_CASE == 93
#define EXPR __builtin_lgammal(ARG(x, (long double)1))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)1;
#elif BUSTER_CASE == 94
#define EXPR __builtin_llrint(ARG(x, (double)2.5))
#define RESULT long long
#define VALID (answer == (long long)2)
static volatile double x = (double)2.5;
#elif BUSTER_CASE == 95
#define EXPR __builtin_llrintf(ARG(x, (float)2.5))
#define RESULT long long
#define VALID (answer == (long long)2)
static volatile float x = (float)2.5;
#elif BUSTER_CASE == 96
#define EXPR __builtin_llrintl(ARG(x, (long double)2.5))
#define RESULT long long
#define VALID (answer == (long long)2)
static volatile long double x = (long double)2.5;
#elif BUSTER_CASE == 97
#define EXPR __builtin_llround(ARG(x, (double)-2.5))
#define RESULT long long
#define VALID (answer == (long long)-3)
static volatile double x = (double)-2.5;
#elif BUSTER_CASE == 98
#define EXPR __builtin_llroundf(ARG(x, (float)-2.5))
#define RESULT long long
#define VALID (answer == (long long)-3)
static volatile float x = (float)-2.5;
#elif BUSTER_CASE == 99
#define EXPR __builtin_llroundl(ARG(x, (long double)-2.5))
#define RESULT long long
#define VALID (answer == (long long)-3)
static volatile long double x = (long double)-2.5;
#elif BUSTER_CASE == 100
#define EXPR __builtin_log(ARG(x, (double)1))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)1;
#elif BUSTER_CASE == 101
#define EXPR __builtin_logf(ARG(x, (float)1))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)1;
#elif BUSTER_CASE == 102
#define EXPR __builtin_logl(ARG(x, (long double)1))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)1;
#elif BUSTER_CASE == 103
#define EXPR __builtin_log10(ARG(x, (double)1))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)1;
#elif BUSTER_CASE == 104
#define EXPR __builtin_log10f(ARG(x, (float)1))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)1;
#elif BUSTER_CASE == 105
#define EXPR __builtin_log10l(ARG(x, (long double)1))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)1;
#elif BUSTER_CASE == 106
#define EXPR __builtin_log1p(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 107
#define EXPR __builtin_log1pf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 108
#define EXPR __builtin_log1pl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 109
#define EXPR __builtin_log2(ARG(x, (double)8))
#define RESULT double
#define VALID (answer == (double)3)
static volatile double x = (double)8;
#elif BUSTER_CASE == 110
#define EXPR __builtin_log2f(ARG(x, (float)8))
#define RESULT float
#define VALID (answer == (float)3)
static volatile float x = (float)8;
#elif BUSTER_CASE == 111
#define EXPR __builtin_log2l(ARG(x, (long double)8))
#define RESULT long double
#define VALID (answer == (long double)3)
static volatile long double x = (long double)8;
#elif BUSTER_CASE == 112
#define EXPR __builtin_logb(ARG(x, (double)16))
#define RESULT double
#define VALID (answer == (double)4)
static volatile double x = (double)16;
#elif BUSTER_CASE == 113
#define EXPR __builtin_logbf(ARG(x, (float)16))
#define RESULT float
#define VALID (answer == (float)4)
static volatile float x = (float)16;
#elif BUSTER_CASE == 114
#define EXPR __builtin_logbl(ARG(x, (long double)16))
#define RESULT long double
#define VALID (answer == (long double)4)
static volatile long double x = (long double)16;
#elif BUSTER_CASE == 115
#define EXPR __builtin_lrint(ARG(x, (double)2.5))
#define RESULT long
#define VALID (answer == (long)2)
static volatile double x = (double)2.5;
#elif BUSTER_CASE == 116
#define EXPR __builtin_lrintf(ARG(x, (float)2.5))
#define RESULT long
#define VALID (answer == (long)2)
static volatile float x = (float)2.5;
#elif BUSTER_CASE == 117
#define EXPR __builtin_lrintl(ARG(x, (long double)2.5))
#define RESULT long
#define VALID (answer == (long)2)
static volatile long double x = (long double)2.5;
#elif BUSTER_CASE == 118
#define EXPR __builtin_lround(ARG(x, (double)-2.5))
#define RESULT long
#define VALID (answer == (long)-3)
static volatile double x = (double)-2.5;
#elif BUSTER_CASE == 119
#define EXPR __builtin_lroundf(ARG(x, (float)-2.5))
#define RESULT long
#define VALID (answer == (long)-3)
static volatile float x = (float)-2.5;
#elif BUSTER_CASE == 120
#define EXPR __builtin_lroundl(ARG(x, (long double)-2.5))
#define RESULT long
#define VALID (answer == (long)-3)
static volatile long double x = (long double)-2.5;
#elif BUSTER_CASE == 121
#define EXPR __builtin_modf(ARG(x, (double)-3.25), &y)
#define RESULT double
#define VALID (answer == (double)-0.25 && y == -3)
static volatile double x = (double)-3.25;
static double y;
#elif BUSTER_CASE == 122
#define EXPR __builtin_modff(ARG(x, (float)-3.25), &y)
#define RESULT float
#define VALID (answer == (float)-0.25 && y == -3)
static volatile float x = (float)-3.25;
static float y;
#elif BUSTER_CASE == 123
#define EXPR __builtin_modfl(ARG(x, (long double)-3.25), &y)
#define RESULT long double
#define VALID (answer == (long double)-0.25 && y == -3)
static volatile long double x = (long double)-3.25;
static long double y;
#elif BUSTER_CASE == 124
#define EXPR __builtin_nan("")
#define RESULT double
#define VALID (answer != answer)
#elif BUSTER_CASE == 125
#define EXPR __builtin_nanf("")
#define RESULT float
#define VALID (answer != answer)
#elif BUSTER_CASE == 126
#define EXPR __builtin_nanl("")
#define RESULT long double
#define VALID (answer != answer)
#elif BUSTER_CASE == 127
#define EXPR __builtin_nearbyint(ARG(x, (double)2.5))
#define RESULT double
#define VALID (answer == (double)2)
static volatile double x = (double)2.5;
#elif BUSTER_CASE == 128
#define EXPR __builtin_nearbyintf(ARG(x, (float)2.5))
#define RESULT float
#define VALID (answer == (float)2)
static volatile float x = (float)2.5;
#elif BUSTER_CASE == 129
#define EXPR __builtin_nearbyintl(ARG(x, (long double)2.5))
#define RESULT long double
#define VALID (answer == (long double)2)
static volatile long double x = (long double)2.5;
#elif BUSTER_CASE == 130
#define EXPR __builtin_nextafter(ARG(x, (double)0), ARG(y, (double)1))
#define RESULT double
#define VALID (answer == (double)0x1p-1074)
static volatile double x = (double)0;
static volatile double y = (double)1;
#elif BUSTER_CASE == 131
#define EXPR __builtin_nextafterf(ARG(x, (float)0), ARG(y, (float)1))
#define RESULT float
#define VALID (answer == (float)0x1p-149f)
static volatile float x = (float)0;
static volatile float y = (float)1;
#elif BUSTER_CASE == 132
#define EXPR __builtin_nextafterl(ARG(x, (long double)0), ARG(y, (long double)1))
#define RESULT long double
#define VALID (answer == (long double)0x1p-16445L)
static volatile long double x = (long double)0;
static volatile long double y = (long double)1;
#elif BUSTER_CASE == 133
#define EXPR __builtin_nexttoward(ARG(x, (double)0), ARG(y, (long double)1))
#define RESULT double
#define VALID (answer == (double)0x1p-1074)
static volatile double x = (double)0;
static volatile long double y = (long double)1;
#elif BUSTER_CASE == 134
#define EXPR __builtin_nexttowardf(ARG(x, (float)0), ARG(y, (long double)1))
#define RESULT float
#define VALID (answer == (float)0x1p-149f)
static volatile float x = (float)0;
static volatile long double y = (long double)1;
#elif BUSTER_CASE == 135
#define EXPR __builtin_nexttowardl(ARG(x, (long double)0), ARG(y, (long double)1))
#define RESULT long double
#define VALID (answer == (long double)0x1p-16445L)
static volatile long double x = (long double)0;
static volatile long double y = (long double)1;
#elif BUSTER_CASE == 136
#define EXPR __builtin_pow(ARG(x, (double)2), ARG(y, (double)3))
#define RESULT double
#define VALID (answer == (double)8)
static volatile double x = (double)2;
static volatile double y = (double)3;
#elif BUSTER_CASE == 137
#define EXPR __builtin_powf(ARG(x, (float)2), ARG(y, (float)3))
#define RESULT float
#define VALID (answer == (float)8)
static volatile float x = (float)2;
static volatile float y = (float)3;
#elif BUSTER_CASE == 138
#define EXPR __builtin_powl(ARG(x, (long double)2), ARG(y, (long double)3))
#define RESULT long double
#define VALID (answer == (long double)8)
static volatile long double x = (long double)2;
static volatile long double y = (long double)3;
#elif BUSTER_CASE == 139
#define EXPR __builtin_remainder(ARG(x, (double)7), ARG(y, (double)2))
#define RESULT double
#define VALID (answer == (double)-1)
static volatile double x = (double)7;
static volatile double y = (double)2;
#elif BUSTER_CASE == 140
#define EXPR __builtin_remainderf(ARG(x, (float)7), ARG(y, (float)2))
#define RESULT float
#define VALID (answer == (float)-1)
static volatile float x = (float)7;
static volatile float y = (float)2;
#elif BUSTER_CASE == 141
#define EXPR __builtin_remainderl(ARG(x, (long double)7), ARG(y, (long double)2))
#define RESULT long double
#define VALID (answer == (long double)-1)
static volatile long double x = (long double)7;
static volatile long double y = (long double)2;
#elif BUSTER_CASE == 142
#define EXPR __builtin_remquo(ARG(x, (double)7), ARG(y, (double)2), &z)
#define RESULT double
#define VALID (answer == (double)-1 && z > 0 && (z & 7) == 4)
static volatile double x = (double)7;
static volatile double y = (double)2;
static int z;
#elif BUSTER_CASE == 143
#define EXPR __builtin_remquof(ARG(x, (float)7), ARG(y, (float)2), &z)
#define RESULT float
#define VALID (answer == (float)-1 && z > 0 && (z & 7) == 4)
static volatile float x = (float)7;
static volatile float y = (float)2;
static int z;
#elif BUSTER_CASE == 144
#define EXPR __builtin_remquol(ARG(x, (long double)7), ARG(y, (long double)2), &z)
#define RESULT long double
#define VALID (answer == (long double)-1 && z > 0 && (z & 7) == 4)
static volatile long double x = (long double)7;
static volatile long double y = (long double)2;
static int z;
#elif BUSTER_CASE == 145
#define EXPR __builtin_rint(ARG(x, (double)2.5))
#define RESULT double
#define VALID (answer == (double)2)
static volatile double x = (double)2.5;
#elif BUSTER_CASE == 146
#define EXPR __builtin_rintf(ARG(x, (float)2.5))
#define RESULT float
#define VALID (answer == (float)2)
static volatile float x = (float)2.5;
#elif BUSTER_CASE == 147
#define EXPR __builtin_rintl(ARG(x, (long double)2.5))
#define RESULT long double
#define VALID (answer == (long double)2)
static volatile long double x = (long double)2.5;
#elif BUSTER_CASE == 148
#define EXPR __builtin_round(ARG(x, (double)-2.5))
#define RESULT double
#define VALID (answer == (double)-3)
static volatile double x = (double)-2.5;
#elif BUSTER_CASE == 149
#define EXPR __builtin_roundf(ARG(x, (float)-2.5))
#define RESULT float
#define VALID (answer == (float)-3)
static volatile float x = (float)-2.5;
#elif BUSTER_CASE == 150
#define EXPR __builtin_roundl(ARG(x, (long double)-2.5))
#define RESULT long double
#define VALID (answer == (long double)-3)
static volatile long double x = (long double)-2.5;
#elif BUSTER_CASE == 151
#define EXPR __builtin_roundeven(ARG(x, (double)2.5))
#define RESULT double
#define VALID (answer == (double)2)
static volatile double x = (double)2.5;
#elif BUSTER_CASE == 152
#define EXPR __builtin_roundevenf(ARG(x, (float)2.5))
#define RESULT float
#define VALID (answer == (float)2)
static volatile float x = (float)2.5;
#elif BUSTER_CASE == 153
#define EXPR __builtin_roundevenl(ARG(x, (long double)2.5))
#define RESULT long double
#define VALID (answer == (long double)2)
static volatile long double x = (long double)2.5;
#elif BUSTER_CASE == 154
#define EXPR __builtin_scalbln(ARG(x, (double)1.5), ARG(y, (long)2))
#define RESULT double
#define VALID (answer == (double)6)
static volatile double x = (double)1.5;
static volatile long y = (long)2;
#elif BUSTER_CASE == 155
#define EXPR __builtin_scalblnf(ARG(x, (float)1.5), ARG(y, (long)2))
#define RESULT float
#define VALID (answer == (float)6)
static volatile float x = (float)1.5;
static volatile long y = (long)2;
#elif BUSTER_CASE == 156
#define EXPR __builtin_scalblnl(ARG(x, (long double)1.5), ARG(y, (long)2))
#define RESULT long double
#define VALID (answer == (long double)6)
static volatile long double x = (long double)1.5;
static volatile long y = (long)2;
#elif BUSTER_CASE == 157
#define EXPR __builtin_scalbn(ARG(x, (double)1.5), ARG(y, (int)2))
#define RESULT double
#define VALID (answer == (double)6)
static volatile double x = (double)1.5;
static volatile int y = (int)2;
#elif BUSTER_CASE == 158
#define EXPR __builtin_scalbnf(ARG(x, (float)1.5), ARG(y, (int)2))
#define RESULT float
#define VALID (answer == (float)6)
static volatile float x = (float)1.5;
static volatile int y = (int)2;
#elif BUSTER_CASE == 159
#define EXPR __builtin_scalbnl(ARG(x, (long double)1.5), ARG(y, (int)2))
#define RESULT long double
#define VALID (answer == (long double)6)
static volatile long double x = (long double)1.5;
static volatile int y = (int)2;
#elif BUSTER_CASE == 160
#define EXPR __builtin_sin(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 161
#define EXPR __builtin_sinf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 162
#define EXPR __builtin_sinl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 163
#define EXPR __builtin_sincos(ARG(x, (double)0), &y, &z)
#define RESULT void
#define VALID (y == 0 && z == 1)
static volatile double x = (double)0;
static double y;
static double z;
#define WRITE_RESULTS 1
#elif BUSTER_CASE == 164
#define EXPR __builtin_sincosf(ARG(x, (float)0), &y, &z)
#define RESULT void
#define VALID (y == 0 && z == 1)
static volatile float x = (float)0;
static float y;
static float z;
#define WRITE_RESULTS 1
#elif BUSTER_CASE == 165
#define EXPR __builtin_sincosl(ARG(x, (long double)0), &y, &z)
#define RESULT void
#define VALID (y == 0 && z == 1)
static volatile long double x = (long double)0;
static long double y;
static long double z;
#define WRITE_RESULTS 1
#elif BUSTER_CASE == 166
#define EXPR __builtin_sinh(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 167
#define EXPR __builtin_sinhf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 168
#define EXPR __builtin_sinhl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 169
#define EXPR __builtin_sqrt(ARG(x, (double)4))
#define RESULT double
#define VALID (answer == (double)2)
static volatile double x = (double)4;
#elif BUSTER_CASE == 170
#define EXPR __builtin_sqrtf(ARG(x, (float)4))
#define RESULT float
#define VALID (answer == (float)2)
static volatile float x = (float)4;
#elif BUSTER_CASE == 171
#define EXPR __builtin_sqrtl(ARG(x, (long double)4))
#define RESULT long double
#define VALID (answer == (long double)2)
static volatile long double x = (long double)4;
#elif BUSTER_CASE == 172
#define EXPR __builtin_tan(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 173
#define EXPR __builtin_tanf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 174
#define EXPR __builtin_tanl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 175
#define EXPR __builtin_tanh(ARG(x, (double)0))
#define RESULT double
#define VALID (answer == (double)0)
static volatile double x = (double)0;
#elif BUSTER_CASE == 176
#define EXPR __builtin_tanhf(ARG(x, (float)0))
#define RESULT float
#define VALID (answer == (float)0)
static volatile float x = (float)0;
#elif BUSTER_CASE == 177
#define EXPR __builtin_tanhl(ARG(x, (long double)0))
#define RESULT long double
#define VALID (answer == (long double)0)
static volatile long double x = (long double)0;
#elif BUSTER_CASE == 178
#define EXPR __builtin_tgamma(ARG(x, (double)3))
#define RESULT double
#define VALID (answer == (double)2)
static volatile double x = (double)3;
#elif BUSTER_CASE == 179
#define EXPR __builtin_tgammaf(ARG(x, (float)3))
#define RESULT float
#define VALID (answer == (float)2)
static volatile float x = (float)3;
#elif BUSTER_CASE == 180
#define EXPR __builtin_tgammal(ARG(x, (long double)3))
#define RESULT long double
#define VALID (answer == (long double)2)
static volatile long double x = (long double)3;
#elif BUSTER_CASE == 181
#define EXPR __builtin_trunc(ARG(x, (double)-2.5))
#define RESULT double
#define VALID (answer == (double)-2)
static volatile double x = (double)-2.5;
#elif BUSTER_CASE == 182
#define EXPR __builtin_truncf(ARG(x, (float)-2.5))
#define RESULT float
#define VALID (answer == (float)-2)
static volatile float x = (float)-2.5;
#elif BUSTER_CASE == 183
#define EXPR __builtin_truncl(ARG(x, (long double)-2.5))
#define RESULT long double
#define VALID (answer == (long double)-2)
static volatile long double x = (long double)-2.5;
#else
#error "define BUSTER_CASE from 1 to 183"
#endif

#if FORM == 1
#define ARG(id, value) id
#if defined(WRITE_RESULTS)
int main(void)
{
    EXPR;
    return !VALID;
}
#else
int main(void)
{
    RESULT answer = EXPR;
    return !VALID;
}
#endif
#elif FORM == 2
#define ARG(id, value) id
#if defined(WRITE_RESULTS)
_Static_assert(__builtin_types_compatible_p(__typeof__(EXPR), void), "void result");
#else
_Static_assert(_Generic((EXPR), RESULT: 1, default: 0), "wrong type");
#endif
int type_checked;
#elif FORM == 3
#define ARG(id, value) value
static RESULT answer = EXPR;
int main(void)
{
    return !VALID;
}
#else
#error "define FORM as 1, 2 or 3"
#endif
