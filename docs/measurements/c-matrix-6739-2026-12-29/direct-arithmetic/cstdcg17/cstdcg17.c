// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if BUSTER_CASE == 1
_Static_assert(_Generic(__builtin_stdc_count_ones(1ull), unsigned int: 1, default: 0), "count_ones type");
int main(void)
{
    return !(__builtin_stdc_count_ones((unsigned char)0) == 0u &&
             __builtin_stdc_count_ones((unsigned char)0xffu) == 8u &&
             __builtin_stdc_count_ones((unsigned short)0xffffu) == 16u &&
             __builtin_stdc_count_ones(0x80000000u) == 1u &&
             __builtin_stdc_count_ones(0xffffffffffffffffull) == 64u);
}
#elif BUSTER_CASE == 2
_Static_assert(_Generic(__builtin_stdc_count_zeros(1ull), unsigned int: 1, default: 0), "count_zeros type");
int main(void)
{
    return !(__builtin_stdc_count_zeros((unsigned char)0) == 8u &&
             __builtin_stdc_count_zeros((unsigned char)0xffu) == 0u &&
             __builtin_stdc_count_zeros((unsigned short)0x00ffu) == 8u &&
             __builtin_stdc_count_zeros(0x80000000u) == 31u &&
             __builtin_stdc_count_zeros(0xffffffffffffffffull) == 0u);
}
#elif BUSTER_CASE == 3
_Static_assert(_Generic(__builtin_stdc_leading_zeros(1ull), unsigned int: 1, default: 0), "leading_zeros type");
int main(void)
{
    return !(__builtin_stdc_leading_zeros((unsigned char)0) == 8u &&
             __builtin_stdc_leading_zeros((unsigned char)0x80u) == 0u &&
             __builtin_stdc_leading_zeros((unsigned short)0xffffu) == 0u &&
             __builtin_stdc_leading_zeros(0x00010000u) == 15u &&
             __builtin_stdc_leading_zeros(0x0000000000000001ull) == 63u);
}
#elif BUSTER_CASE == 4
_Static_assert(_Generic(__builtin_stdc_leading_ones(1ull), unsigned int: 1, default: 0), "leading_ones type");
int main(void)
{
    return !(__builtin_stdc_leading_ones((unsigned char)0) == 0u &&
             __builtin_stdc_leading_ones((unsigned char)0xffu) == 8u &&
             __builtin_stdc_leading_ones((unsigned short)0xfffeu) == 15u &&
             __builtin_stdc_leading_ones(0x80000000u) == 1u &&
             __builtin_stdc_leading_ones(0xffffffffffffffffull) == 64u);
}
#elif BUSTER_CASE == 5
_Static_assert(_Generic(__builtin_stdc_trailing_zeros(1ull), unsigned int: 1, default: 0), "trailing_zeros type");
int main(void)
{
    return !(__builtin_stdc_trailing_zeros((unsigned char)0) == 8u &&
             __builtin_stdc_trailing_zeros((unsigned char)0x80u) == 7u &&
             __builtin_stdc_trailing_zeros((unsigned short)0x8000u) == 15u &&
             __builtin_stdc_trailing_zeros(0x80000000u) == 31u &&
             __builtin_stdc_trailing_zeros(0xffffffffffffffffull) == 0u);
}
#elif BUSTER_CASE == 6
_Static_assert(_Generic(__builtin_stdc_trailing_ones(1ull), unsigned int: 1, default: 0), "trailing_ones type");
int main(void)
{
    return !(__builtin_stdc_trailing_ones((unsigned char)0xffu) == 8u &&
             __builtin_stdc_trailing_ones((unsigned char)0) == 0u &&
             __builtin_stdc_trailing_ones((unsigned short)0x7fffu) == 15u &&
             __builtin_stdc_trailing_ones(0x00000001u) == 1u &&
             __builtin_stdc_trailing_ones(0xffffffffffffffffull) == 64u);
}
#elif BUSTER_CASE == 7
_Static_assert(_Generic(__builtin_stdc_first_leading_one(1ull), unsigned int: 1, default: 0), "first_leading_one type");
int main(void)
{
    return !(__builtin_stdc_first_leading_one((unsigned char)0) == 0u &&
             __builtin_stdc_first_leading_one((unsigned char)0x80u) == 1u &&
             __builtin_stdc_first_leading_one((unsigned short)0x0001u) == 16u &&
             __builtin_stdc_first_leading_one(0x00000001u) == 32u &&
             __builtin_stdc_first_leading_one(0x8000000000000000ull) == 1u &&
             __builtin_stdc_first_leading_one(0x0000000000000001ull) == 64u);
}
#elif BUSTER_CASE == 8
_Static_assert(_Generic(__builtin_stdc_first_leading_zero(1ull), unsigned int: 1, default: 0), "first_leading_zero type");
int main(void)
{
    return !(__builtin_stdc_first_leading_zero((unsigned char)0xffu) == 0u &&
             __builtin_stdc_first_leading_zero((unsigned char)0xfeu) == 8u &&
             __builtin_stdc_first_leading_zero((unsigned char)0) == 1u &&
             __builtin_stdc_first_leading_zero((unsigned short)0xfffeu) == 16u &&
             __builtin_stdc_first_leading_zero(0xfffffffeu) == 32u &&
             __builtin_stdc_first_leading_zero(0xffffffffffffffffull) == 0u);
}
#elif BUSTER_CASE == 9
_Static_assert(_Generic(__builtin_stdc_first_trailing_one(1ull), unsigned int: 1, default: 0), "first_trailing_one type");
int main(void)
{
    return !(__builtin_stdc_first_trailing_one((unsigned char)0) == 0u &&
             __builtin_stdc_first_trailing_one((unsigned char)0xffu) == 1u &&
             __builtin_stdc_first_trailing_one((unsigned char)0x80u) == 8u &&
             __builtin_stdc_first_trailing_one((unsigned short)0x8000u) == 16u &&
             __builtin_stdc_first_trailing_one(0x80000000u) == 32u &&
             __builtin_stdc_first_trailing_one(0x8000000000000000ull) == 64u);
}
#elif BUSTER_CASE == 10
_Static_assert(_Generic(__builtin_stdc_first_trailing_zero(1ull), unsigned int: 1, default: 0), "first_trailing_zero type");
int main(void)
{
    return !(__builtin_stdc_first_trailing_zero((unsigned char)0xffu) == 0u &&
             __builtin_stdc_first_trailing_zero((unsigned char)0xfeu) == 1u &&
             __builtin_stdc_first_trailing_zero((unsigned char)0x01u) == 2u &&
             __builtin_stdc_first_trailing_zero((unsigned char)0) == 1u &&
             __builtin_stdc_first_trailing_zero((unsigned short)0x7fffu) == 16u &&
             __builtin_stdc_first_trailing_zero(~0x8000000000000000ull) == 64u);
}
#elif BUSTER_CASE == 11
_Static_assert(_Generic(__builtin_stdc_has_single_bit(1ull), _Bool: 1, default: 0), "has_single_bit type");
int main(void)
{
    return !(!__builtin_stdc_has_single_bit((unsigned char)0) &&
             __builtin_stdc_has_single_bit((unsigned char)0x80u) &&
             !__builtin_stdc_has_single_bit((unsigned short)0xffffu) &&
             __builtin_stdc_has_single_bit(0x80000000u) &&
             !__builtin_stdc_has_single_bit(0x8000000000000001ull) &&
             __builtin_stdc_has_single_bit(0x8000000000000000ull));
}
#elif BUSTER_CASE == 12
_Static_assert(_Generic(__builtin_stdc_bit_width(1ull), unsigned int: 1, default: 0), "bit_width type");
int main(void)
{
    return !(__builtin_stdc_bit_width((unsigned char)0) == 0u &&
             __builtin_stdc_bit_width((unsigned char)0x80u) == 8u &&
             __builtin_stdc_bit_width((unsigned short)0x0100u) == 9u &&
             __builtin_stdc_bit_width(0xffffffffu) == 32u &&
             __builtin_stdc_bit_width(0x8000000000000000ull) == 64u);
}
#elif BUSTER_CASE == 13
_Static_assert(_Generic(__builtin_stdc_bit_floor((unsigned char)1u), unsigned char: 1, default: 0) &&
               _Generic(__builtin_stdc_bit_floor((unsigned short)1u), unsigned short: 1, default: 0) && _Generic(__builtin_stdc_bit_floor(1ull), unsigned long long: 1, default: 0), "bit_floor type");
int main(void)
{
    return !(__builtin_stdc_bit_floor((unsigned char)0) == (unsigned char)0 &&
             __builtin_stdc_bit_floor((unsigned char)0xffu) == (unsigned char)0x80u &&
             __builtin_stdc_bit_floor((unsigned short)0xffffu) == (unsigned short)0x8000u &&
             __builtin_stdc_bit_floor(0xffffffffu) == 0x80000000u &&
             __builtin_stdc_bit_floor(0xffffffffffffffffull) == 0x8000000000000000ull);
}
#elif BUSTER_CASE == 14
_Static_assert(_Generic(__builtin_stdc_bit_ceil((unsigned char)1u), unsigned char: 1, default: 0) &&
               _Generic(__builtin_stdc_bit_ceil((unsigned short)1u), unsigned short: 1, default: 0) && _Generic(__builtin_stdc_bit_ceil(1ull), unsigned long long: 1, default: 0), "bit_ceil type");
int main(void)
{
    return !(__builtin_stdc_bit_ceil((unsigned char)0) == (unsigned char)1 &&
             __builtin_stdc_bit_ceil((unsigned char)0x7fu) == (unsigned char)0x80u &&
             __builtin_stdc_bit_ceil((unsigned short)0x0101u) == (unsigned short)0x0200u &&
             __builtin_stdc_bit_ceil(0x80000000u) == 0x80000000u &&
             __builtin_stdc_bit_ceil(~0x8000000000000000ull) == 0x8000000000000000ull);
}
#elif BUSTER_CASE == 15
int main(void)
{
    return !(__builtin_stdc_leading_zeros((unsigned char)0) == 8u &&
             __builtin_stdc_leading_zeros((unsigned short)0) == 16u &&
             __builtin_stdc_leading_zeros(0u) == 32u &&
             __builtin_stdc_leading_zeros(0ul) == 64u &&
             __builtin_stdc_leading_zeros(0ull) == 64u &&
             __builtin_stdc_bit_width(0ul) == 0u &&
             __builtin_stdc_bit_ceil((unsigned short)0) == (unsigned short)1);
}
#elif BUSTER_CASE == 16
int main(void)
{
    return !(__builtin_stdc_bit_ceil((unsigned char)0x80u) == (unsigned char)0x80u &&
             __builtin_stdc_bit_ceil((unsigned short)0x8000u) == (unsigned short)0x8000u &&
             __builtin_stdc_bit_ceil(0x80000000u) == 0x80000000u &&
             __builtin_stdc_bit_ceil(0x8000000000000000ul) == 0x8000000000000000ul &&
             __builtin_stdc_bit_ceil(0x8000000000000000ull) == 0x8000000000000000ull &&
             __builtin_stdc_bit_floor(0x8000000000000000ul) == 0x8000000000000000ul &&
             __builtin_stdc_bit_floor(0xfffffffffffffffful) == 0x8000000000000000ul);
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
