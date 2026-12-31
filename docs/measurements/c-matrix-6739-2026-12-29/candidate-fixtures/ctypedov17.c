// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <limits.h>

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to a value from 1 through 16"
#elif BUSTER_CASE == 1
int main(void)
{
    int r = 0, a = 7, b = 9;
    volatile int hi = INT_MAX, lo = INT_MIN;
    _Static_assert(_Generic((r), int: 1, default: 0) && _Generic(__builtin_sadd_overflow(1, 2, &r), _Bool: 1, default: 0) && _Generic(__builtin_ssub_overflow(1, 2, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_sadd_overflow(hi, 1, &r);
    return !(ok == 1 && r == INT_MIN && __builtin_sadd_overflow(a++, 1, &r) == 0 && a == 8 && r == 8
        && __builtin_ssub_overflow(lo, 1, &r) == 1 && r == INT_MAX && __builtin_ssub_overflow(b--, 2, &r) == 0 && b == 8 && r == 7);
}
#elif BUSTER_CASE == 2
int main(void)
{
    int r = 0;
    volatile int v = INT_MIN;
    int a = INT_MAX;
    _Static_assert(_Generic((r), int: 1, default: 0) && _Generic(__builtin_smul_overflow(1, 2, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_smul_overflow(v, -1, &r);
    return !(ok == 1 && r == INT_MIN && __builtin_smul_overflow(a--, 1, &r) == 0 && a == INT_MAX - 1 && r == INT_MAX);
}
#elif BUSTER_CASE == 3
int main(void)
{
    long r = 0;
    volatile long hi = LONG_MAX;
    long a = LONG_MIN;
    _Static_assert(_Generic((r), long: 1, default: 0) && _Generic(__builtin_saddl_overflow(1L, 2L, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_saddl_overflow(hi, 1L, &r);
    return !(ok == 1 && r == LONG_MIN && __builtin_saddl_overflow(LONG_MIN, LONG_MAX, &r) == 0 && r == -1L && __builtin_saddl_overflow(a++, 0L, &r) == 0 && a == LONG_MIN + 1L && r == LONG_MIN);
}
#elif BUSTER_CASE == 4
int main(void)
{
    long r = 0;
    volatile long lo = LONG_MIN;
    long a = LONG_MAX;
    _Static_assert(_Generic((r), long: 1, default: 0) && _Generic(__builtin_ssubl_overflow(1L, 2L, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_ssubl_overflow(lo, 1L, &r);
    return !(ok == 1 && r == LONG_MAX && __builtin_ssubl_overflow(LONG_MAX, LONG_MAX, &r) == 0 && r == 0L && __builtin_ssubl_overflow(a--, 0L, &r) == 0 && a == LONG_MAX - 1L && r == LONG_MAX);
}
#elif BUSTER_CASE == 5
int main(void)
{
    long r = 0;
    volatile long v = LONG_MIN;
    long a = LONG_MAX;
    _Static_assert(_Generic((r), long: 1, default: 0) && _Generic(__builtin_smull_overflow(1L, 2L, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_smull_overflow(v, -1L, &r);
    return !(ok == 1 && r == LONG_MIN && __builtin_smull_overflow(a--, 1L, &r) == 0 && a == LONG_MAX - 1L && r == LONG_MAX);
}
#elif BUSTER_CASE == 6
int main(void)
{
    long long r = 0;
    volatile long long hi = LLONG_MAX;
    long long a = LLONG_MIN;
    _Static_assert(_Generic((r), long long: 1, default: 0) && _Generic(__builtin_saddll_overflow(1LL, 2LL, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_saddll_overflow(hi, 1LL, &r);
    return !(ok == 1 && r == LLONG_MIN && __builtin_saddll_overflow(LLONG_MIN, LLONG_MAX, &r) == 0 && r == -1LL && __builtin_saddll_overflow(a++, 0LL, &r) == 0 && a == LLONG_MIN + 1LL && r == LLONG_MIN);
}
#elif BUSTER_CASE == 7
int main(void)
{
    long long r = 0;
    volatile long long lo = LLONG_MIN;
    long long a = LLONG_MAX;
    _Static_assert(_Generic((r), long long: 1, default: 0) && _Generic(__builtin_ssubll_overflow(1LL, 2LL, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_ssubll_overflow(lo, 1LL, &r);
    return !(ok == 1 && r == LLONG_MAX && __builtin_ssubll_overflow(LLONG_MAX, LLONG_MAX, &r) == 0 && r == 0LL && __builtin_ssubll_overflow(a--, 0LL, &r) == 0 && a == LLONG_MAX - 1LL && r == LLONG_MAX);
}
#elif BUSTER_CASE == 8
int main(void)
{
    long long r = 0;
    volatile long long v = LLONG_MIN;
    long long a = LLONG_MAX;
    _Static_assert(_Generic((r), long long: 1, default: 0) && _Generic(__builtin_smulll_overflow(1LL, 2LL, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_smulll_overflow(v, -1LL, &r);
    return !(ok == 1 && r == LLONG_MIN && __builtin_smulll_overflow(a--, 1LL, &r) == 0 && a == LLONG_MAX - 1LL && r == LLONG_MAX);
}
#elif BUSTER_CASE == 9
int main(void)
{
    unsigned int r = 0, a = 7u, b = 9u;
    volatile unsigned int hi = UINT_MAX, lo = 0u;
    _Static_assert(_Generic((r), unsigned int: 1, default: 0) && _Generic(__builtin_uadd_overflow(1u, 2u, &r), _Bool: 1, default: 0) && _Generic(__builtin_usub_overflow(1u, 2u, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_uadd_overflow(hi, 1u, &r);
    return !(ok == 1 && r == 0u && __builtin_uadd_overflow(a++, 1u, &r) == 0 && a == 8u && r == 8u
        && __builtin_usub_overflow(lo, 1u, &r) == 1 && r == UINT_MAX && __builtin_usub_overflow(b--, 2u, &r) == 0 && b == 8u && r == 7u);
}
#elif BUSTER_CASE == 10
int main(void)
{
    unsigned int r = 0, a = UINT_MAX;
    volatile unsigned int v = UINT_MAX;
    _Static_assert(_Generic((r), unsigned int: 1, default: 0) && _Generic(__builtin_umul_overflow(1u, 2u, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_umul_overflow(v, 2u, &r);
    return !(ok == 1 && r == UINT_MAX - 1u && __builtin_umul_overflow(a--, 1u, &r) == 0 && a == UINT_MAX - 1u && r == UINT_MAX && __builtin_umul_overflow(0u, UINT_MAX, &r) == 0 && r == 0u);
}
#elif BUSTER_CASE == 11
int main(void)
{
    unsigned long r = 0, a = ULONG_MAX;
    volatile unsigned long hi = ULONG_MAX;
    _Static_assert(_Generic((r), unsigned long: 1, default: 0) && _Generic(__builtin_uaddl_overflow(1UL, 2UL, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_uaddl_overflow(hi, 1UL, &r);
    return !(ok == 1 && r == 0UL && __builtin_uaddl_overflow(a--, 0UL, &r) == 0 && a == ULONG_MAX - 1UL && r == ULONG_MAX);
}
#elif BUSTER_CASE == 12
int main(void)
{
    unsigned long r = 0, a = ULONG_MAX;
    volatile unsigned long lo = 0UL;
    _Static_assert(_Generic((r), unsigned long: 1, default: 0) && _Generic(__builtin_usubl_overflow(1UL, 2UL, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_usubl_overflow(lo, 1UL, &r);
    return !(ok == 1 && r == ULONG_MAX && __builtin_usubl_overflow(a--, 0UL, &r) == 0 && a == ULONG_MAX - 1UL && r == ULONG_MAX && __builtin_usubl_overflow(ULONG_MAX, ULONG_MAX, &r) == 0 && r == 0UL);
}
#elif BUSTER_CASE == 13
int main(void)
{
    unsigned long r = 0, a = ULONG_MAX;
    volatile unsigned long v = ULONG_MAX;
    _Static_assert(_Generic((r), unsigned long: 1, default: 0) && _Generic(__builtin_umull_overflow(1UL, 2UL, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_umull_overflow(v, 2UL, &r);
    return !(ok == 1 && r == ULONG_MAX - 1UL && __builtin_umull_overflow(a--, 1UL, &r) == 0 && a == ULONG_MAX - 1UL && r == ULONG_MAX && __builtin_umull_overflow(0UL, ULONG_MAX, &r) == 0 && r == 0UL);
}
#elif BUSTER_CASE == 14
int main(void)
{
    unsigned long long r = 0, a = ULLONG_MAX;
    volatile unsigned long long hi = ULLONG_MAX;
    _Static_assert(_Generic((r), unsigned long long: 1, default: 0) && _Generic(__builtin_uaddll_overflow(1ULL, 2ULL, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_uaddll_overflow(hi, 1ULL, &r);
    return !(ok == 1 && r == 0ULL && __builtin_uaddll_overflow(a--, 0ULL, &r) == 0 && a == ULLONG_MAX - 1ULL && r == ULLONG_MAX);
}
#elif BUSTER_CASE == 15
int main(void)
{
    unsigned long long r = 0, a = ULLONG_MAX;
    volatile unsigned long long lo = 0ULL;
    _Static_assert(_Generic((r), unsigned long long: 1, default: 0) && _Generic(__builtin_usubll_overflow(1ULL, 2ULL, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_usubll_overflow(lo, 1ULL, &r);
    return !(ok == 1 && r == ULLONG_MAX && __builtin_usubll_overflow(a--, 0ULL, &r) == 0 && a == ULLONG_MAX - 1ULL && r == ULLONG_MAX && __builtin_usubll_overflow(ULLONG_MAX, ULLONG_MAX, &r) == 0 && r == 0ULL);
}
#elif BUSTER_CASE == 16
int main(void)
{
    unsigned long long r = 0, a = ULLONG_MAX;
    volatile unsigned long long v = ULLONG_MAX;
    _Static_assert(_Generic((r), unsigned long long: 1, default: 0) && _Generic(__builtin_umulll_overflow(1ULL, 2ULL, &r), _Bool: 1, default: 0), "types");
    _Bool ok = __builtin_umulll_overflow(v, 2ULL, &r);
    return !(ok == 1 && r == ULLONG_MAX - 1ULL && __builtin_umulll_overflow(a--, 1ULL, &r) == 0 && a == ULLONG_MAX - 1ULL && r == ULLONG_MAX && __builtin_umulll_overflow(0ULL, ULLONG_MAX, &r) == 0 && r == 0ULL);
}
#else
#error "define BUSTER_CASE to a value from 1 through 16"
#endif
