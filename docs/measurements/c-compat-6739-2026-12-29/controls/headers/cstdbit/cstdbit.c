/*
 * C23 <stdbit.h> generic stdc_ conformance fixture.
 * Select one case with -DBUSTER_CASE=N for N from 1 through 16.
 * Values assume Linux x86-64 widths 8, 16, 32, 64, 64 bits.
 */

#if BUSTER_CASE == 1
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0x0fu;
    unsigned short us = (unsigned short)0x0fffu;
    unsigned int ui = 0x0fffffffu;
    unsigned long ul = 0x0fffffffffffffffUL;
    unsigned long long ull = 0x0fffffffffffffffULL;
    unsigned int evals = 0;

    /* N3220 7.18.3: 0x0f patterns have four leading zeros. */
    if (stdc_leading_zeros(uc) != 4u || stdc_leading_zeros(us) != 4u ||
        stdc_leading_zeros(ui) != 4u || stdc_leading_zeros(ul) != 4u ||
        stdc_leading_zeros(ull) != 4u)
        return 1;
    /* N3220 7.18.3: leading_zeros(0) is width 8, 16, 32, 64, 64. */
    if (stdc_leading_zeros((unsigned char)0) != 8u ||
        stdc_leading_zeros((unsigned short)0) != 16u ||
        stdc_leading_zeros(0u) != 32u ||
        stdc_leading_zeros(0ul) != 64u ||
        stdc_leading_zeros(0ull) != 64u)
        return 2;
    /* N3220 7.18.3: the macro evaluates its argument once. */
    if (stdc_leading_zeros((unsigned char)(evals++, uc)) != 4u || evals != 1u)
        return 3;

    return 0;
}

#elif BUSTER_CASE == 2
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0xc0u;
    unsigned short us = (unsigned short)0xc000u;
    unsigned int ui = 0xc0000000u;
    unsigned long ul = 0xc000000000000000UL;
    unsigned long long ull = 0xc000000000000000ULL;
    unsigned int evals = 0;

    /* N3220 7.18.4: 0xc0 patterns have two leading ones. */
    if (stdc_leading_ones(uc) != 2u || stdc_leading_ones(us) != 2u ||
        stdc_leading_ones(ui) != 2u || stdc_leading_ones(ul) != 2u ||
        stdc_leading_ones(ull) != 2u)
        return 1;
    /* N3220 7.18.4: leading_ones(0) is 0; all ones is width 8..64. */
    if (stdc_leading_ones((unsigned char)0) != 0u ||
        stdc_leading_ones((unsigned short)0) != 0u ||
        stdc_leading_ones(0u) != 0u ||
        stdc_leading_ones(0ul) != 0u ||
        stdc_leading_ones(0ull) != 0u)
        return 2;
    if (stdc_leading_ones((unsigned char)0xffu) != 8u ||
        stdc_leading_ones((unsigned short)0xffffu) != 16u ||
        stdc_leading_ones(0xffffffffu) != 32u ||
        stdc_leading_ones(0xffffffffffffffffUL) != 64u ||
        stdc_leading_ones(0xffffffffffffffffULL) != 64u)
        return 3;
    /* N3220 7.18.4: the macro evaluates its argument once. */
    if (stdc_leading_ones((unsigned char)(evals++, uc)) != 2u || evals != 1u)
        return 4;

    return 0;
}

#elif BUSTER_CASE == 3
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0xf0u;
    unsigned short us = (unsigned short)0xfff0u;
    unsigned int ui = 0xfffffff0u;
    unsigned long ul = 0xfffffffffffffff0UL;
    unsigned long long ull = 0xfffffffffffffff0ULL;
    unsigned int evals = 0;

    /* N3220 7.18.5: 0xf0 patterns have four trailing zeros. */
    if (stdc_trailing_zeros(uc) != 4u || stdc_trailing_zeros(us) != 4u ||
        stdc_trailing_zeros(ui) != 4u || stdc_trailing_zeros(ul) != 4u ||
        stdc_trailing_zeros(ull) != 4u)
        return 1;
    /* N3220 7.18.5: trailing_zeros(0) is width 8, 16, 32, 64, 64. */
    if (stdc_trailing_zeros((unsigned char)0) != 8u ||
        stdc_trailing_zeros((unsigned short)0) != 16u ||
        stdc_trailing_zeros(0u) != 32u ||
        stdc_trailing_zeros(0ul) != 64u ||
        stdc_trailing_zeros(0ull) != 64u)
        return 2;
    /* N3220 7.18.5: the macro evaluates its argument once. */
    if (stdc_trailing_zeros((unsigned char)(evals++, uc)) != 4u || evals != 1u)
        return 3;

    return 0;
}

#elif BUSTER_CASE == 4
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0x0fu;
    unsigned short us = (unsigned short)0x000fu;
    unsigned int ui = 0x0000000fu;
    unsigned long ul = 0x000000000000000fUL;
    unsigned long long ull = 0x000000000000000fULL;
    unsigned int evals = 0;

    /* N3220 7.18.6: 0x0f patterns have four trailing ones. */
    if (stdc_trailing_ones(uc) != 4u || stdc_trailing_ones(us) != 4u ||
        stdc_trailing_ones(ui) != 4u || stdc_trailing_ones(ul) != 4u ||
        stdc_trailing_ones(ull) != 4u)
        return 1;
    /* N3220 7.18.6: trailing_ones(0) is 0; all ones is width 8..64. */
    if (stdc_trailing_ones((unsigned char)0) != 0u ||
        stdc_trailing_ones((unsigned short)0) != 0u ||
        stdc_trailing_ones(0u) != 0u ||
        stdc_trailing_ones(0ul) != 0u ||
        stdc_trailing_ones(0ull) != 0u)
        return 2;
    if (stdc_trailing_ones((unsigned char)0xffu) != 8u ||
        stdc_trailing_ones((unsigned short)0xffffu) != 16u ||
        stdc_trailing_ones(0xffffffffu) != 32u ||
        stdc_trailing_ones(0xffffffffffffffffUL) != 64u ||
        stdc_trailing_ones(0xffffffffffffffffULL) != 64u)
        return 3;
    /* N3220 7.18.6: the macro evaluates its argument once. */
    if (stdc_trailing_ones((unsigned char)(evals++, uc)) != 4u || evals != 1u)
        return 4;

    return 0;
}

#elif BUSTER_CASE == 5
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0xe0u;
    unsigned short us = (unsigned short)0xe000u;
    unsigned int ui = 0xe0000000u;
    unsigned long ul = 0xe000000000000000UL;
    unsigned long long ull = 0xe000000000000000ULL;
    unsigned int evals = 0;

    /* N3220 7.18.7: 0xe0 patterns first zero is position 4. */
    if (stdc_first_leading_zero(uc) != 4u ||
        stdc_first_leading_zero(us) != 4u ||
        stdc_first_leading_zero(ui) != 4u ||
        stdc_first_leading_zero(ul) != 4u ||
        stdc_first_leading_zero(ull) != 4u)
        return 1;
    /* N3220 7.18.7: zero -> 1 (top bit is zero); all ones -> 0. */
    if (stdc_first_leading_zero((unsigned char)0) != 1u ||
        stdc_first_leading_zero((unsigned short)0) != 1u ||
        stdc_first_leading_zero(0u) != 1u ||
        stdc_first_leading_zero(0ul) != 1u ||
        stdc_first_leading_zero(0ull) != 1u)
        return 2;
    if (stdc_first_leading_zero((unsigned char)0xffu) != 0u ||
        stdc_first_leading_zero((unsigned short)0xffffu) != 0u ||
        stdc_first_leading_zero(0xffffffffu) != 0u ||
        stdc_first_leading_zero(0xffffffffffffffffUL) != 0u ||
        stdc_first_leading_zero(0xffffffffffffffffULL) != 0u)
        return 3;
    /* N3220 7.18.7: the macro evaluates its argument once. */
    if (stdc_first_leading_zero((unsigned char)(evals++, uc)) != 4u ||
        evals != 1u)
        return 4;

    return 0;
}

#elif BUSTER_CASE == 6
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0x1fu;
    unsigned short us = (unsigned short)0x1fffu;
    unsigned int ui = 0x1fffffffu;
    unsigned long ul = 0x1fffffffffffffffUL;
    unsigned long long ull = 0x1fffffffffffffffULL;
    unsigned int evals = 0;

    /* N3220 7.18.8: 0x1f patterns first one is position 4. */
    if (stdc_first_leading_one(uc) != 4u ||
        stdc_first_leading_one(us) != 4u ||
        stdc_first_leading_one(ui) != 4u ||
        stdc_first_leading_one(ul) != 4u ||
        stdc_first_leading_one(ull) != 4u)
        return 1;
    /* N3220 7.18.8: first_leading_one(0) is 0 in every width. */
    if (stdc_first_leading_one((unsigned char)0) != 0u ||
        stdc_first_leading_one((unsigned short)0) != 0u ||
        stdc_first_leading_one(0u) != 0u ||
        stdc_first_leading_one(0ul) != 0u ||
        stdc_first_leading_one(0ull) != 0u)
        return 2;
    /* N3220 7.18.8: the macro evaluates its argument once. */
    if (stdc_first_leading_one((unsigned char)(evals++, uc)) != 4u ||
        evals != 1u)
        return 3;

    return 0;
}

#elif BUSTER_CASE == 7
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0x07u;
    unsigned short us = (unsigned short)0x0007u;
    unsigned int ui = 0x00000007u;
    unsigned long ul = 0x0000000000000007UL;
    unsigned long long ull = 0x0000000000000007ULL;
    unsigned int evals = 0;

    /* N3220 7.18.9: 0x07 patterns first zero is position 4. */
    if (stdc_first_trailing_zero(uc) != 4u ||
        stdc_first_trailing_zero(us) != 4u ||
        stdc_first_trailing_zero(ui) != 4u ||
        stdc_first_trailing_zero(ul) != 4u ||
        stdc_first_trailing_zero(ull) != 4u)
        return 1;
    /* N3220 7.18.9: zero -> 1 (low bit is zero); all ones -> 0. */
    if (stdc_first_trailing_zero((unsigned char)0) != 1u ||
        stdc_first_trailing_zero((unsigned short)0) != 1u ||
        stdc_first_trailing_zero(0u) != 1u ||
        stdc_first_trailing_zero(0ul) != 1u ||
        stdc_first_trailing_zero(0ull) != 1u)
        return 2;
    if (stdc_first_trailing_zero((unsigned char)0xffu) != 0u ||
        stdc_first_trailing_zero((unsigned short)0xffffu) != 0u ||
        stdc_first_trailing_zero(0xffffffffu) != 0u ||
        stdc_first_trailing_zero(0xffffffffffffffffUL) != 0u ||
        stdc_first_trailing_zero(0xffffffffffffffffULL) != 0u)
        return 3;
    /* N3220 7.18.9: the macro evaluates its argument once. */
    if (stdc_first_trailing_zero((unsigned char)(evals++, uc)) != 4u ||
        evals != 1u)
        return 4;

    return 0;
}

#elif BUSTER_CASE == 8
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0x08u;
    unsigned short us = (unsigned short)0x0008u;
    unsigned int ui = 0x00000008u;
    unsigned long ul = 0x0000000000000008UL;
    unsigned long long ull = 0x0000000000000008ULL;
    unsigned int evals = 0;

    /* N3220 7.18.10: 0x08 patterns first one is position 4. */
    if (stdc_first_trailing_one(uc) != 4u ||
        stdc_first_trailing_one(us) != 4u ||
        stdc_first_trailing_one(ui) != 4u ||
        stdc_first_trailing_one(ul) != 4u ||
        stdc_first_trailing_one(ull) != 4u)
        return 1;
    /* N3220 7.18.10: first_trailing_one(0) is 0 in every width. */
    if (stdc_first_trailing_one((unsigned char)0) != 0u ||
        stdc_first_trailing_one((unsigned short)0) != 0u ||
        stdc_first_trailing_one(0u) != 0u ||
        stdc_first_trailing_one(0ul) != 0u ||
        stdc_first_trailing_one(0ull) != 0u)
        return 2;
    /* N3220 7.18.10: the macro evaluates its argument once. */
    if (stdc_first_trailing_one((unsigned char)(evals++, uc)) != 4u ||
        evals != 1u)
        return 3;

    return 0;
}

#elif BUSTER_CASE == 9
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0xa5u;
    unsigned short us = (unsigned short)0xa5a5u;
    unsigned int ui = 0xa5a5a5a5u;
    unsigned long ul = 0xa5a5a5a5a5a5a5a5UL;
    unsigned long long ull = 0xa5a5a5a5a5a5a5a5ULL;
    unsigned int evals = 0;

    /* N3220 7.18.12: 0xa5 patterns have 4, 8, 16, 32, 32 one bits. */
    if (stdc_count_ones(uc) != 4u || stdc_count_ones(us) != 8u ||
        stdc_count_ones(ui) != 16u || stdc_count_ones(ul) != 32u ||
        stdc_count_ones(ull) != 32u)
        return 1;
    /* N3220 7.18.12: count_ones(0) is 0 in every width. */
    if (stdc_count_ones((unsigned char)0) != 0u ||
        stdc_count_ones((unsigned short)0) != 0u ||
        stdc_count_ones(0u) != 0u ||
        stdc_count_ones(0ul) != 0u ||
        stdc_count_ones(0ull) != 0u)
        return 2;
    /* N3220 7.18.12: the macro evaluates its argument once. */
    if (stdc_count_ones((unsigned char)(evals++, uc)) != 4u || evals != 1u)
        return 3;

    return 0;
}

#elif BUSTER_CASE == 10
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0xa5u;
    unsigned short us = (unsigned short)0xa5a5u;
    unsigned int ui = 0xa5a5a5a5u;
    unsigned long ul = 0xa5a5a5a5a5a5a5a5UL;
    unsigned long long ull = 0xa5a5a5a5a5a5a5a5ULL;
    unsigned int evals = 0;

    /* N3220 7.18.11: 0xa5 patterns have 4, 8, 16, 32, 32 zero bits. */
    if (stdc_count_zeros(uc) != 4u || stdc_count_zeros(us) != 8u ||
        stdc_count_zeros(ui) != 16u || stdc_count_zeros(ul) != 32u ||
        stdc_count_zeros(ull) != 32u)
        return 1;
    /* N3220 7.18.11: count_zeros(0) is width 8, 16, 32, 64, 64. */
    if (stdc_count_zeros((unsigned char)0) != 8u ||
        stdc_count_zeros((unsigned short)0) != 16u ||
        stdc_count_zeros(0u) != 32u ||
        stdc_count_zeros(0ul) != 64u ||
        stdc_count_zeros(0ull) != 64u)
        return 2;
    /* N3220 7.18.11: the macro evaluates its argument once. */
    if (stdc_count_zeros((unsigned char)(evals++, uc)) != 4u || evals != 1u)
        return 3;

    return 0;
}

#elif BUSTER_CASE == 11
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0x80u;
    unsigned short us = (unsigned short)0x8000u;
    unsigned int ui = 0x80000000u;
    unsigned long ul = 0x8000000000000000UL;
    unsigned long long ull = 0x8000000000000000ULL;
    unsigned int evals = 0;

    /* N3220 7.18.13: 0x8000.. patterns have one bit (true). */
    if (stdc_has_single_bit(uc) != 1 || stdc_has_single_bit(us) != 1 ||
        stdc_has_single_bit(ui) != 1 || stdc_has_single_bit(ul) != 1 ||
        stdc_has_single_bit(ull) != 1)
        return 1;
    /* N3220 7.18.13: 0xc0 patterns and zero have no single bit. */
    if (stdc_has_single_bit((unsigned char)0xc0u) != 0 ||
        stdc_has_single_bit((unsigned short)0xc000u) != 0 ||
        stdc_has_single_bit(0xc0000000u) != 0 ||
        stdc_has_single_bit(0xc000000000000000UL) != 0 ||
        stdc_has_single_bit(0xc000000000000000ULL) != 0)
        return 2;
    if (stdc_has_single_bit((unsigned char)0) != 0 ||
        stdc_has_single_bit((unsigned short)0) != 0 ||
        stdc_has_single_bit(0u) != 0 ||
        stdc_has_single_bit(0ul) != 0 ||
        stdc_has_single_bit(0ull) != 0)
        return 3;
    /* N3220 7.18.13: the macro evaluates its argument once. */
    if (stdc_has_single_bit((unsigned char)(evals++, uc)) != 1 ||
        evals != 1u)
        return 4;

    return 0;
}

#elif BUSTER_CASE == 12
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0x0fu;
    unsigned short us = (unsigned short)0x0fffu;
    unsigned int ui = 0x0fffffffu;
    unsigned long ul = 0x0fffffffffffffffUL;
    unsigned long long ull = 0x0fffffffffffffffULL;
    unsigned int evals = 0;

    /* N3220 7.18.14: widths are 4, 12, 28, 60, 60. */
    if (stdc_bit_width(uc) != 4u || stdc_bit_width(us) != 12u ||
        stdc_bit_width(ui) != 28u || stdc_bit_width(ul) != 60u ||
        stdc_bit_width(ull) != 60u)
        return 1;
    /* N3220 7.18.14: bit_width(0) is 0 in every width. */
    if (stdc_bit_width((unsigned char)0) != 0u ||
        stdc_bit_width((unsigned short)0) != 0u ||
        stdc_bit_width(0u) != 0u ||
        stdc_bit_width(0ul) != 0u ||
        stdc_bit_width(0ull) != 0u)
        return 2;
    /* N3220 7.18.14: the macro evaluates its argument once. */
    if (stdc_bit_width((unsigned char)(evals++, uc)) != 4u || evals != 1u)
        return 3;

    return 0;
}

#elif BUSTER_CASE == 13
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0x2fu;
    unsigned short us = (unsigned short)0x2222u;
    unsigned int ui = 0x22222222u;
    unsigned long ul = 0x2222222222222222UL;
    unsigned long long ull = 0x2222222222222222ULL;
    unsigned int evals = 0;

    /* N3220 7.18.15: largest power of two not above each 0x2 pattern. */
    if (stdc_bit_floor(uc) != 0x20u ||
        stdc_bit_floor(us) != 0x2000u ||
        stdc_bit_floor(ui) != 0x20000000u ||
        stdc_bit_floor(ul) != 0x2000000000000000UL ||
        stdc_bit_floor(ull) != 0x2000000000000000ULL)
        return 1;
    /* N3220 7.18.15: bit_floor(0) is 0 in every width. */
    if (stdc_bit_floor((unsigned char)0) != 0u ||
        stdc_bit_floor((unsigned short)0) != 0u ||
        stdc_bit_floor(0u) != 0u ||
        stdc_bit_floor(0ul) != 0u ||
        stdc_bit_floor(0ull) != 0u)
        return 2;
    /* N3220 7.18.15: the macro evaluates its argument once. */
    if (stdc_bit_floor((unsigned char)(evals++, uc)) != 0x20u ||
        evals != 1u)
        return 3;

    return 0;
}

#elif BUSTER_CASE == 14
#include <stdbit.h>

int main(void)
{
    unsigned char uc = (unsigned char)0x21u;
    unsigned short us = (unsigned short)0x2001u;
    unsigned int ui = 0x20000001u;
    unsigned long ul = 0x2000000000000001UL;
    unsigned long long ull = 0x2000000000000001ULL;
    unsigned int evals = 0;

    /* N3220 7.18.16: rounds each value up to 0x40, 0x4000, 0x40000000... */
    if (stdc_bit_ceil(uc) != 0x40u ||
        stdc_bit_ceil(us) != 0x4000u ||
        stdc_bit_ceil(ui) != 0x40000000u ||
        stdc_bit_ceil(ul) != 0x4000000000000000UL ||
        stdc_bit_ceil(ull) != 0x4000000000000000ULL)
        return 1;
    /* N3220 7.18.16: bit_ceil(0) is 1 in every width. */
    if (stdc_bit_ceil((unsigned char)0) != 1u ||
        stdc_bit_ceil((unsigned short)0) != 1u ||
        stdc_bit_ceil(0u) != 1u ||
        stdc_bit_ceil(0ul) != 1u ||
        stdc_bit_ceil(0ull) != 1u)
        return 2;
    /* N3220 7.18.16: the macro evaluates its argument once. */
    if (stdc_bit_ceil((unsigned char)(evals++, uc)) != 0x40u || evals != 1u)
        return 3;

    return 0;
}

#elif BUSTER_CASE == 15
#include <stdbit.h>

int main(void)
{
    unsigned int evals = 0;

    /* N3220 7.18.3: stdc_leading_zeros_uc(0x0f) is 4, zero is 8, ff is 0. */
    if (stdc_leading_zeros_uc((unsigned char)0x0fu) != 4u)
        return 1;
    if (stdc_leading_zeros_uc((unsigned char)0) != 8u)
        return 2;
    if (stdc_leading_zeros_uc((unsigned char)0xffu) != 0u)
        return 3;
    /* N3220 7.18.3: the suffixed form evaluates its argument once. */
    if (stdc_leading_zeros_uc((unsigned char)(evals++, 0x0fu)) != 4u ||
        evals != 1u)
        return 4;

    return 0;
}

#elif BUSTER_CASE == 16
#include <stdbit.h>

int main(void)
{
    unsigned int evals = 0;

    /* N3220 7.18.16: stdc_bit_ceil_ull(0) is 1. */
    if (stdc_bit_ceil_ull(0ULL) != 1ULL)
        return 1;
    /* N3220 7.18.16: 0x2000000000000001 rounds up to 0x4000000000000000. */
    if (stdc_bit_ceil_ull(0x2000000000000001ULL) !=
        0x4000000000000000ULL)
        return 2;
    /* N3220 7.18.16: a power of two is unchanged. */
    if (stdc_bit_ceil_ull(0x40ULL) != 0x40ULL)
        return 3;
    /* N3220 7.18.16: the suffixed form evaluates its argument once. */
    if (stdc_bit_ceil_ull((unsigned long long)(evals++, 0x40ULL)) != 0x40ULL ||
        evals != 1u)
        return 4;

    return 0;
}

#else
#error "BUSTER_CASE must select a value from 1 through 16"
#endif
