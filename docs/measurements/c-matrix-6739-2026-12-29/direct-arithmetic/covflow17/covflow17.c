// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE in 1..16"
#elif BUSTER_CASE == 1
int main(void) {
    int r = 0;
    _Static_assert(_Generic(__builtin_sadd_overflow(1, 2, &r), _Bool: 1, default: 0), "sadd bool");
    return !(__builtin_sadd_overflow(2147483647, 1, &r) && r == (-2147483647 - 1)
        && __builtin_sadd_overflow(-2147483647 - 1, -1, &r) && r == 2147483647
        && !__builtin_sadd_overflow(-2147483647 - 1, 1, &r) && r == -2147483647);
}
#elif BUSTER_CASE == 2
int main(void) {
    long slot[2] = {0, 0};
    int i = 0;
    _Static_assert(_Generic(__builtin_saddl_overflow(1L, 2L, &slot[0]), _Bool: 1, default: 0), "saddl bool");
    _Bool ov = __builtin_saddl_overflow(9223372036854775807L, 1L, &slot[i++]);
    return !(ov && i == 1 && slot[0] == (-9223372036854775807L - 1L)
        && !__builtin_saddl_overflow(-9223372036854775807L - 1L, 1L, &slot[1])
        && slot[1] == -9223372036854775807L);
}
#elif BUSTER_CASE == 3
int main(void) {
    long long r = 0;
    _Static_assert(_Generic(__builtin_saddll_overflow(1LL, 2LL, &r), _Bool: 1, default: 0), "saddll bool");
    return !(__builtin_saddll_overflow(9223372036854775807LL, 1LL, &r) && r == (-9223372036854775807LL - 1LL)
        && __builtin_saddll_overflow(-9223372036854775807LL - 1LL, -1LL, &r) && r == 9223372036854775807LL
        && !__builtin_saddll_overflow(-9223372036854775807LL - 1LL, 1LL, &r) && r == -9223372036854775807LL);
}
#elif BUSTER_CASE == 4
int main(void) {
    int r = 0;
    _Static_assert(_Generic(__builtin_ssub_overflow(1, 2, &r), _Bool: 1, default: 0), "ssub bool");
    return !(__builtin_ssub_overflow(-2147483647 - 1, 1, &r) && r == 2147483647
        && __builtin_ssub_overflow(2147483647, -1, &r) && r == (-2147483647 - 1)
        && !__builtin_ssub_overflow(-2147483647 - 1, -1, &r) && r == -2147483647);
}
#elif BUSTER_CASE == 5
int main(void) {
    long r = 0;
    _Static_assert(_Generic(__builtin_ssubl_overflow(1L, 2L, &r), _Bool: 1, default: 0), "ssubl bool");
    return !(__builtin_ssubl_overflow(-9223372036854775807L - 1L, 1L, &r) && r == 9223372036854775807L
        && __builtin_ssubl_overflow(9223372036854775807L, -1L, &r) && r == (-9223372036854775807L - 1L)
        && !__builtin_ssubl_overflow(9223372036854775807L, 1L, &r) && r == 9223372036854775806L);
}
#elif BUSTER_CASE == 6
int main(void) {
    long long r = 0;
    _Static_assert(_Generic(__builtin_ssubll_overflow(1LL, 2LL, &r), _Bool: 1, default: 0), "ssubll bool");
    return !(__builtin_ssubll_overflow(-9223372036854775807LL - 1LL, 1LL, &r) && r == 9223372036854775807LL
        && __builtin_ssubll_overflow(9223372036854775807LL, -1LL, &r) && r == (-9223372036854775807LL - 1LL)
        && !__builtin_ssubll_overflow(9223372036854775807LL, 1LL, &r) && r == 9223372036854775806LL);
}
#elif BUSTER_CASE == 7
int main(void) {
    int r = 0;
    _Static_assert(_Generic(__builtin_smul_overflow(1, 2, &r), _Bool: 1, default: 0), "smul bool");
    return !(__builtin_smul_overflow(2147483647, 2, &r) && r == -2
        && __builtin_smul_overflow(-2147483647 - 1, -1, &r) && r == (-2147483647 - 1)
        && !__builtin_smul_overflow(12345, -67, &r) && r == -827115);
}
#elif BUSTER_CASE == 8
int main(void) {
    long r = 0;
    _Static_assert(_Generic(__builtin_smull_overflow(1L, 2L, &r), _Bool: 1, default: 0), "smull bool");
    return !(__builtin_smull_overflow(9223372036854775807L, 2L, &r) && r == -2L
        && __builtin_smull_overflow(-9223372036854775807L - 1L, -1L, &r) && r == (-9223372036854775807L - 1L)
        && !__builtin_smull_overflow(123456789L, -1000L, &r) && r == -123456789000L);
}
#elif BUSTER_CASE == 9
int main(void) {
    long long r = 0;
    _Static_assert(_Generic(__builtin_smulll_overflow(1LL, 2LL, &r), _Bool: 1, default: 0), "smulll bool");
    return !(__builtin_smulll_overflow(9223372036854775807LL, 2LL, &r) && r == -2LL
        && __builtin_smulll_overflow(-9223372036854775807LL - 1LL, -1LL, &r) && r == (-9223372036854775807LL - 1LL)
        && !__builtin_smulll_overflow(123456789LL, -1000LL, &r) && r == -123456789000LL);
}
#elif BUSTER_CASE == 10
int main(void) {
    unsigned int r = 0;
    _Static_assert(_Generic(__builtin_uadd_overflow(1U, 2U, &r), _Bool: 1, default: 0), "uadd bool");
    return !(__builtin_uadd_overflow(4294967295U, 1U, &r) && r == 0U
        && !__builtin_uadd_overflow(4000000000U, 294967295U, &r) && r == 4294967295U);
}
#elif BUSTER_CASE == 11
int main(void) {
    unsigned long r = 0;
    _Static_assert(_Generic(__builtin_uaddl_overflow(1UL, 2UL, &r), _Bool: 1, default: 0), "uaddl bool");
    return !(__builtin_uaddl_overflow(18446744073709551615UL, 1UL, &r) && r == 0UL
        && !__builtin_uaddl_overflow(18446744073709551614UL, 1UL, &r) && r == 18446744073709551615UL);
}
#elif BUSTER_CASE == 12
int main(void) {
    unsigned long long r = 0;
    _Static_assert(_Generic(__builtin_uaddll_overflow(1ULL, 2ULL, &r), _Bool: 1, default: 0), "uaddll bool");
    return !(__builtin_uaddll_overflow(18446744073709551615ULL, 1ULL, &r) && r == 0ULL
        && !__builtin_uaddll_overflow(18446744073709551614ULL, 1ULL, &r) && r == 18446744073709551615ULL);
}
#elif BUSTER_CASE == 13
int main(void) {
    unsigned int r = 0;
    _Static_assert(_Generic(__builtin_usub_overflow(1U, 2U, &r), _Bool: 1, default: 0), "usub bool");
    return !(__builtin_usub_overflow(0U, 1U, &r) && r == 4294967295U
        && !__builtin_usub_overflow(10U, 3U, &r) && r == 7U);
}
#elif BUSTER_CASE == 14
int main(void) {
    unsigned long a = 0;
    unsigned long long c = 0;
    _Static_assert(_Generic(__builtin_usubl_overflow(1UL, 2UL, &a), _Bool: 1, default: 0), "usubl bool");
    _Static_assert(_Generic(__builtin_usubll_overflow(1ULL, 2ULL, &c), _Bool: 1, default: 0), "usubll bool");
    return !(__builtin_usubl_overflow(0UL, 1UL, &a) && a == 18446744073709551615UL
        && !__builtin_usubl_overflow(10UL, 3UL, &a) && a == 7UL
        && __builtin_usubll_overflow(0ULL, 1ULL, &c) && c == 18446744073709551615ULL
        && !__builtin_usubll_overflow(10ULL, 3ULL, &c) && c == 7ULL);
}
#elif BUSTER_CASE == 15
int main(void) {
    unsigned int r = 0;
    _Static_assert(_Generic(__builtin_umul_overflow(1U, 2U, &r), _Bool: 1, default: 0), "umul bool");
    return !(__builtin_umul_overflow(4294967295U, 2U, &r) && r == 4294967294U
        && !__builtin_umul_overflow(3U, 7U, &r) && r == 21U);
}
#elif BUSTER_CASE == 16
int main(void) {
    unsigned long a = 0;
    unsigned long long c = 0;
    _Static_assert(_Generic(__builtin_umull_overflow(1UL, 2UL, &a), _Bool: 1, default: 0), "umull bool");
    _Static_assert(_Generic(__builtin_umulll_overflow(1ULL, 2ULL, &c), _Bool: 1, default: 0), "umulll bool");
    return !(__builtin_umull_overflow(18446744073709551615UL, 2UL, &a) && a == 18446744073709551614UL
        && !__builtin_umull_overflow(3UL, 7UL, &a) && a == 21UL
        && __builtin_umulll_overflow(18446744073709551615ULL, 2ULL, &c) && c == 18446744073709551614ULL
        && !__builtin_umulll_overflow(3ULL, 7ULL, &c) && c == 21ULL);
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
