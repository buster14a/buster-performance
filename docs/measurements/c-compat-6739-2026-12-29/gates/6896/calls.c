// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

#if BUSTER_CASE == 1
#define EXPR __builtin_exp10(ARG(x, (double)1.0))
#define RESULT double
#define VALID (answer > (double)9.999L && answer < (double)10.001L)
static volatile double x = (double)1.0;
#elif BUSTER_CASE == 2
#define EXPR __builtin_exp10f(ARG(x, (float)1.0))
#define RESULT float
#define VALID (answer > (float)9.999L && answer < (float)10.001L)
static volatile float x = (float)1.0;
#elif BUSTER_CASE == 3
#define EXPR __builtin_exp10l(ARG(x, (long double)1.0))
#define RESULT long double
#define VALID (answer > (long double)9.999L && answer < (long double)10.001L)
static volatile long double x = (long double)1.0;
#elif BUSTER_CASE == 4
#define EXPR __builtin_powi(ARG(x, (double)2.0), ARG(k, -3))
#define RESULT double
#define VALID (answer == (double)0.125)
static volatile double x = (double)2.0;
static volatile int k = -3;
#elif BUSTER_CASE == 5
#define EXPR __builtin_powif(ARG(x, (float)2.0), ARG(k, -3))
#define RESULT float
#define VALID (answer == (float)0.125)
static volatile float x = (float)2.0;
static volatile int k = -3;
#elif BUSTER_CASE == 6
#define EXPR __builtin_powil(ARG(x, (long double)2.0), ARG(k, -3))
#define RESULT long double
#define VALID (answer == (long double)0.125)
static volatile long double x = (long double)2.0;
static volatile int k = -3;
#else
#error Select BUSTER_CASE
#endif

#if FORM == 1
#define ARG(id, value) id
int main(void)
{
    RESULT answer = EXPR;
    return !VALID;
}
#elif FORM == 2
#define ARG(id, value) id
_Static_assert(_Generic((EXPR), RESULT: 1, default: 0), "wrong type");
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
