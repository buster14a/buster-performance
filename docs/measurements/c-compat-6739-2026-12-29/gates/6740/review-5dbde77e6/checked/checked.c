// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 <stdckdint.h> matrix: cases 1..5 use ckd_add, 6..10 ckd_sub, and
// 11..15 ckd_mul. Compile one case with -DBUSTER_CASE=N; main returns 0
// when every check matches and nonzero on a mismatch.
#include <limits.h>
#include <stdint.h>
#include <stdckdint.h>

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to an integer from 1 to 15"
#elif BUSTER_CASE < 1 || BUSTER_CASE > 15
#error "BUSTER_CASE must be from 1 to 15"
#endif

#if BUSTER_CASE == 1
// ckd_add: int endpoints with zero, zero plus zero, and overflow past both endpoints.
int main(void)
{
    int status = 0;
    int result = 0;
    int a = INT_MAX;
    int b = 0;
    if (ckd_add(&result, a, b) || result != INT_MAX)
    {
        status = 1;
    }
    a = INT_MIN;
    b = 0;
    if (ckd_add(&result, a, b) || result != INT_MIN)
    {
        status = 2;
    }
    a = 0;
    b = 0;
    if (ckd_add(&result, a, b) || result != 0)
    {
        status = 3;
    }
    a = INT_MAX;
    b = 1;
    if (!ckd_add(&result, a, b))
    {
        status = 4;
    }
    a = INT_MIN;
    b = -1;
    if (!ckd_add(&result, a, b))
    {
        status = 5;
    }
    return status;
}
#elif BUSTER_CASE == 2
// ckd_add: zero identities, signed cancellation, and UINT64_MAX plus zero endpoint.
int main(void)
{
    int status = 0;
    int result = 0;
    int a = -17;
    int b = 0;
    uint64_t uresult = 1;
    uint64_t ua = UINT64_MAX;
    uint64_t ub = 0;
    if (ckd_add(&result, a, b) || result != -17)
    {
        status = 1;
    }
    a = 0;
    b = 23;
    if (ckd_add(&result, a, b) || result != 23)
    {
        status = 2;
    }
    a = -25;
    b = 25;
    if (ckd_add(&result, a, b) || result != 0)
    {
        status = 3;
    }
    if (ckd_add(&uresult, ua, ub) || uresult != UINT64_MAX)
    {
        status = 4;
    }
    return status;
}
#elif BUSTER_CASE == 3
// ckd_add: mixed signed/unsigned sums use mathematical values; unsigned result rejects negative sums.
int main(void)
{
    int status = 0;
    int64_t sresult = 0;
    uint64_t uresult = 0;
    int sa = -8;
    unsigned int ub = 5u;
    uint64_t umax = UINT64_MAX;
    int one = 1;
    if (ckd_add(&sresult, sa, ub) || sresult != -3)
    {
        status = 1;
    }
    sa = -1;
    ub = 0u;
    if (ckd_add(&sresult, sa, ub) || sresult != -1)
    {
        status = 2;
    }
    if (!ckd_add(&uresult, sa, ub))
    {
        status = 3;
    }
    sa = -1;
    ub = 3u;
    if (ckd_add(&uresult, sa, ub) || uresult != 2)
    {
        status = 4;
    }
    if (!ckd_add(&uresult, umax, one))
    {
        status = 5;
    }
    return status;
}
#elif BUSTER_CASE == 4
// ckd_add: narrow signed char/short results store in-range values and report true beyond their limits.
int main(void)
{
    int status = 0;
    signed char sc = 0;
    short sh = 0;
    int a = -200;
    int b = 150;
    if (ckd_add(&sc, a, b) || sc != -50)
    {
        status = 1;
    }
    a = SCHAR_MAX - 1;
    b = 1;
    if (ckd_add(&sc, a, b) || sc != SCHAR_MAX)
    {
        status = 2;
    }
    a = SCHAR_MAX;
    b = 1;
    if (!ckd_add(&sc, a, b))
    {
        status = 3;
    }
    a = SHRT_MIN + 1;
    b = -1;
    if (ckd_add(&sh, a, b) || sh != SHRT_MIN)
    {
        status = 4;
    }
    a = SHRT_MAX;
    b = 1;
    if (!ckd_add(&sh, a, b))
    {
        status = 5;
    }
    a = SHRT_MIN;
    b = -1;
    if (!ckd_add(&sh, a, b))
    {
        status = 6;
    }
    return status;
}
#elif BUSTER_CASE == 5
// ckd_add: each operand side effect occurs once on distinct objects for fit and overflow.
int main(void)
{
    int status = 0;
    int result = 0;
    int left = 10;
    int right = 20;
    if (ckd_add(&result, left++, right++) || result != 30 || left != 11 || right != 21)
    {
        status = 1;
    }
    left = INT_MAX - 1;
    right = 2;
    if (!ckd_add(&result, left++, right++) || left != INT_MAX || right != 3)
    {
        status = 2;
    }
    return status;
}
#elif BUSTER_CASE == 6
// ckd_sub: int endpoints with zero, zero minus zero, and overflow past both endpoints.
int main(void)
{
    int status = 0;
    int result = 0;
    int a = INT_MIN;
    int b = 0;
    if (ckd_sub(&result, a, b) || result != INT_MIN)
    {
        status = 1;
    }
    a = INT_MAX;
    b = 0;
    if (ckd_sub(&result, a, b) || result != INT_MAX)
    {
        status = 2;
    }
    a = 0;
    b = 0;
    if (ckd_sub(&result, a, b) || result != 0)
    {
        status = 3;
    }
    a = INT_MIN;
    b = 1;
    if (!ckd_sub(&result, a, b))
    {
        status = 4;
    }
    a = INT_MAX;
    b = -1;
    if (!ckd_sub(&result, a, b))
    {
        status = 5;
    }
    return status;
}
#elif BUSTER_CASE == 7
// ckd_sub: zero identities, self-cancellation, and subtraction beyond INT_MIN/INT_MAX.
int main(void)
{
    int status = 0;
    int result = 0;
    int a = -17;
    int b = 0;
    if (ckd_sub(&result, a, b) || result != -17)
    {
        status = 1;
    }
    a = 0;
    b = 23;
    if (ckd_sub(&result, a, b) || result != -23)
    {
        status = 2;
    }
    a = -25;
    b = -25;
    if (ckd_sub(&result, a, b) || result != 0)
    {
        status = 3;
    }
    a = 0;
    b = INT_MIN;
    if (!ckd_sub(&result, a, b))
    {
        status = 4;
    }
    a = INT_MAX;
    b = INT_MIN;
    if (!ckd_sub(&result, a, b))
    {
        status = 5;
    }
    return status;
}
#elif BUSTER_CASE == 8
// ckd_sub: mixed signed/unsigned differences, unsigned target underflow, and 64-bit endpoints.
int main(void)
{
    int status = 0;
    int64_t sresult = 0;
    uint64_t uresult = 0;
    int sa = 0;
    unsigned int ub = 1u;
    int64_t smax = INT64_MAX;
    int64_t smin = INT64_MIN;
    int64_t szero = 0;
    int64_t sone = 1;
    uint64_t uzero = 0;
    uint64_t uone = 1;
    if (ckd_sub(&sresult, sa, ub) || sresult != -1)
    {
        status = 1;
    }
    sa = -3;
    ub = 5u;
    if (ckd_sub(&sresult, sa, ub) || sresult != -8)
    {
        status = 2;
    }
    sa = -1;
    ub = 0u;
    if (!ckd_sub(&uresult, sa, ub))
    {
        status = 3;
    }
    if (ckd_sub(&sresult, smax, szero) || sresult != INT64_MAX)
    {
        status = 4;
    }
    if (ckd_sub(&sresult, smin, szero) || sresult != INT64_MIN)
    {
        status = 5;
    }
    if (!ckd_sub(&sresult, smin, sone))
    {
        status = 6;
    }
    if (!ckd_sub(&uresult, uzero, uone))
    {
        status = 7;
    }
    return status;
}
#elif BUSTER_CASE == 9
// ckd_sub: narrow signed char/short results fit at their limits and overflow just below them.
int main(void)
{
    int status = 0;
    signed char sc = 0;
    short sh = 0;
    int a = 100;
    int b = 150;
    if (ckd_sub(&sc, a, b) || sc != -50)
    {
        status = 1;
    }
    a = SCHAR_MIN + 1;
    b = 1;
    if (ckd_sub(&sc, a, b) || sc != SCHAR_MIN)
    {
        status = 2;
    }
    a = SCHAR_MIN;
    b = 1;
    if (!ckd_sub(&sc, a, b))
    {
        status = 3;
    }
    a = SHRT_MIN + 1;
    b = 1;
    if (ckd_sub(&sh, a, b) || sh != SHRT_MIN)
    {
        status = 4;
    }
    a = SHRT_MIN;
    b = 1;
    if (!ckd_sub(&sh, a, b))
    {
        status = 5;
    }
    return status;
}
#elif BUSTER_CASE == 10
// ckd_sub: each operand side effect occurs once on distinct objects for fit and overflow.
int main(void)
{
    int status = 0;
    int result = 0;
    int left = 50;
    int right = 8;
    if (ckd_sub(&result, left++, right++) || result != 42 || left != 51 || right != 9)
    {
        status = 1;
    }
    left = INT_MIN;
    right = 1;
    if (!ckd_sub(&result, left++, right++) || left != INT_MIN + 1 || right != 2)
    {
        status = 2;
    }
    return status;
}
#elif BUSTER_CASE == 11
// ckd_mul: int endpoints, zero, negative products, and overflow with negative multipliers.
int main(void)
{
    int status = 0;
    int result = 0;
    int a = INT_MAX;
    int b = 1;
    if (ckd_mul(&result, a, b) || result != INT_MAX)
    {
        status = 1;
    }
    a = INT_MIN;
    b = 0;
    if (ckd_mul(&result, a, b) || result != 0)
    {
        status = 2;
    }
    a = INT_MIN;
    b = 1;
    if (ckd_mul(&result, a, b) || result != INT_MIN)
    {
        status = 3;
    }
    a = INT_MAX;
    b = -1;
    if (ckd_mul(&result, a, b) || result != -INT_MAX)
    {
        status = 4;
    }
    a = INT_MIN;
    b = -1;
    if (!ckd_mul(&result, a, b))
    {
        status = 5;
    }
    a = INT_MAX;
    b = -2;
    if (!ckd_mul(&result, a, b))
    {
        status = 6;
    }
    return status;
}
#elif BUSTER_CASE == 12
// ckd_mul: 64-bit endpoints, mixed signed/unsigned products, and 64-bit overflow.
int main(void)
{
    int status = 0;
    int64_t sresult = 0;
    uint64_t uresult = 0;
    int64_t sa = INT64_MAX;
    int sb = 1;
    uint64_t ua = UINT64_MAX;
    unsigned int ub = 1u;
    int na = -3;
    unsigned int nb = 4u;
    int neg = -1;
    uint64_t two = 2u;
    if (ckd_mul(&sresult, sa, sb) || sresult != INT64_MAX)
    {
        status = 1;
    }
    sa = INT64_MIN;
    if (ckd_mul(&sresult, sa, sb) || sresult != INT64_MIN)
    {
        status = 2;
    }
    if (ckd_mul(&uresult, ua, ub) || uresult != UINT64_MAX)
    {
        status = 3;
    }
    if (ckd_mul(&sresult, na, nb) || sresult != -12)
    {
        status = 4;
    }
    sa = INT64_MIN;
    sb = -1;
    if (!ckd_mul(&sresult, sa, sb))
    {
        status = 5;
    }
    if (!ckd_mul(&uresult, neg, two))
    {
        status = 6;
    }
    nb = 2u;
    if (!ckd_mul(&uresult, ua, nb))
    {
        status = 7;
    }
    return status;
}
#elif BUSTER_CASE == 13
// ckd_mul: zero with extreme operands, mixed-sign fit, and negative product into unsigned.
int main(void)
{
    int status = 0;
    int64_t sresult = 7;
    uint64_t uresult = 9;
    int zero = 0;
    int64_t smin = INT64_MIN;
    unsigned int uzero = 0u;
    uint64_t umax = UINT64_MAX;
    int neg = -7;
    unsigned int upos = 6u;
    if (ckd_mul(&sresult, zero, smin) || sresult != 0)
    {
        status = 1;
    }
    if (ckd_mul(&uresult, uzero, umax) || uresult != 0)
    {
        status = 2;
    }
    if (ckd_mul(&sresult, neg, upos) || sresult != -42)
    {
        status = 3;
    }
    if (!ckd_mul(&uresult, neg, upos))
    {
        status = 4;
    }
    return status;
}
#elif BUSTER_CASE == 14
// ckd_mul: narrow signed char/short results with negative products, endpoints, and overflow.
int main(void)
{
    int status = 0;
    signed char sc = 0;
    short sh = 0;
    int a = -10;
    int b = 12;
    if (ckd_mul(&sc, a, b) || sc != -120)
    {
        status = 1;
    }
    b = 13;
    if (!ckd_mul(&sc, a, b))
    {
        status = 2;
    }
    a = -200;
    b = 100;
    if (ckd_mul(&sh, a, b) || sh != -20000)
    {
        status = 3;
    }
    b = 200;
    if (!ckd_mul(&sh, a, b))
    {
        status = 4;
    }
    a = SHRT_MAX;
    b = 1;
    if (ckd_mul(&sh, a, b) || sh != SHRT_MAX)
    {
        status = 5;
    }
    a = SHRT_MIN;
    if (ckd_mul(&sh, a, b) || sh != SHRT_MIN)
    {
        status = 6;
    }
    return status;
}
#elif BUSTER_CASE == 15
// ckd_mul: each operand side effect occurs once on distinct objects for fit and overflow.
int main(void)
{
    int status = 0;
    int result = 0;
    int left = 6;
    int right = 7;
    if (ckd_mul(&result, left++, right++) || result != 42 || left != 7 || right != 8)
    {
        status = 1;
    }
    left = INT_MAX - 1;
    right = 2;
    if (!ckd_mul(&result, left++, right++) || left != INT_MAX || right != 3)
    {
        status = 2;
    }
    return status;
}
#else
#error "BUSTER_CASE must be from 1 to 15"
#endif
