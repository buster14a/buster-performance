// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C17 conformance controls for the GCC and Clang __builtin_stdc_* builtins, selected one per -DBUSTER_CASE=1..16.
#if BUSTER_CASE == 1
int main(void)
{
    return __builtin_stdc_count_zeros((unsigned char)0) != 8 ||
        __builtin_stdc_count_zeros((unsigned char)0xf0) != 4 ||
        __builtin_stdc_count_zeros((unsigned short)0xffff) != 0 ||
        __builtin_stdc_count_zeros(0xffffffffU) != 0 ||
        __builtin_stdc_count_zeros(0UL) != 64 ||
        __builtin_stdc_count_zeros(0xffffffffffffffffULL) != 0;
}
#elif BUSTER_CASE == 2
int main(void)
{
    return __builtin_stdc_count_ones((unsigned char)0) != 0 ||
        __builtin_stdc_count_ones((unsigned char)0xff) != 8 ||
        __builtin_stdc_count_ones((unsigned short)0x00f0) != 4 ||
        __builtin_stdc_count_ones(0xffffffffU) != 32 ||
        __builtin_stdc_count_ones(0xffffffffffffffffUL) != 64 ||
        __builtin_stdc_count_ones(0x8000000000000000ULL) != 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    return __builtin_stdc_leading_zeros((unsigned char)0) != 8 ||
        __builtin_stdc_leading_zeros((unsigned char)1) != 7 ||
        __builtin_stdc_leading_zeros((unsigned short)0) != 16 ||
        __builtin_stdc_leading_zeros(1U) != 31 ||
        __builtin_stdc_leading_zeros(0xffffffffffffffffUL) != 0 ||
        __builtin_stdc_leading_zeros(0ULL) != 64;
}
#elif BUSTER_CASE == 4
int main(void)
{
    return __builtin_stdc_leading_ones((unsigned char)0) != 0 ||
        __builtin_stdc_leading_ones((unsigned char)0xff) != 8 ||
        __builtin_stdc_leading_ones((unsigned short)0xffff) != 16 ||
        __builtin_stdc_leading_ones(0xf0000000U) != 4 ||
        __builtin_stdc_leading_ones(0xf000000000000000UL) != 4 ||
        __builtin_stdc_leading_ones(0xffffffffffffffffULL) != 64;
}
#elif BUSTER_CASE == 5
int main(void)
{
    return __builtin_stdc_trailing_zeros((unsigned char)0) != 8 ||
        __builtin_stdc_trailing_zeros((unsigned char)0x80) != 7 ||
        __builtin_stdc_trailing_zeros((unsigned short)0) != 16 ||
        __builtin_stdc_trailing_zeros(0x80000000U) != 31 ||
        __builtin_stdc_trailing_zeros(0x8000000000000000UL) != 63 ||
        __builtin_stdc_trailing_zeros(0xffffffffffffffffULL) != 0;
}
#elif BUSTER_CASE == 6
int main(void)
{
    return __builtin_stdc_trailing_ones((unsigned char)0) != 0 ||
        __builtin_stdc_trailing_ones((unsigned char)0xff) != 8 ||
        __builtin_stdc_trailing_ones((unsigned short)0xffff) != 16 ||
        __builtin_stdc_trailing_ones(0x00000007U) != 3 ||
        __builtin_stdc_trailing_ones(0xffffffffffffffffUL) != 64 ||
        __builtin_stdc_trailing_ones(0xffffffffffffffffULL) != 64;
}
#elif BUSTER_CASE == 7
int main(void)
{
    return __builtin_stdc_first_leading_one((unsigned char)0) != 0 ||
        __builtin_stdc_first_leading_one((unsigned char)1) != 8 ||
        __builtin_stdc_first_leading_one((unsigned short)1) != 16 ||
        __builtin_stdc_first_leading_one(0x00100000U) != 12 ||
        __builtin_stdc_first_leading_one(0xffffffffffffffffUL) != 1 ||
        __builtin_stdc_first_leading_one(0x0001000000000000ULL) != 16;
}
#elif BUSTER_CASE == 8
int main(void)
{
    return __builtin_stdc_first_leading_zero((unsigned char)0) != 1 ||
        __builtin_stdc_first_leading_zero((unsigned char)0xff) != 0 ||
        __builtin_stdc_first_leading_zero((unsigned short)0xffff) != 0 ||
        __builtin_stdc_first_leading_zero(0x80000000U) != 2 ||
        __builtin_stdc_first_leading_zero(0xffffffffffffffffUL) != 0 ||
        __builtin_stdc_first_leading_zero(0x8000000000000000ULL) != 2;
}
#elif BUSTER_CASE == 9
int main(void)
{
    return __builtin_stdc_first_trailing_one((unsigned char)0) != 0 ||
        __builtin_stdc_first_trailing_one((unsigned char)0x80) != 8 ||
        __builtin_stdc_first_trailing_one((unsigned short)0x8000) != 16 ||
        __builtin_stdc_first_trailing_one(0x80000000U) != 32 ||
        __builtin_stdc_first_trailing_one(0xffffffffffffffffUL) != 1 ||
        __builtin_stdc_first_trailing_one(0x8000000000000000ULL) != 64;
}
#elif BUSTER_CASE == 10
int main(void)
{
    return __builtin_stdc_first_trailing_zero((unsigned char)0) != 1 ||
        __builtin_stdc_first_trailing_zero((unsigned char)0xff) != 0 ||
        __builtin_stdc_first_trailing_zero((unsigned short)0xffff) != 0 ||
        __builtin_stdc_first_trailing_zero(0xffffffffU) != 0 ||
        __builtin_stdc_first_trailing_zero(0xffffffffffffffffUL) != 0 ||
        __builtin_stdc_first_trailing_zero(0x7fffffffffffffffULL) != 64;
}
#elif BUSTER_CASE == 11
int main(void)
{
    return __builtin_stdc_bit_width((unsigned char)0) != 0 ||
        __builtin_stdc_bit_width((unsigned char)0xff) != 8 ||
        __builtin_stdc_bit_width((unsigned short)0xffff) != 16 ||
        __builtin_stdc_bit_width(0x80000000U) != 32 ||
        __builtin_stdc_bit_width(0xffffffffffffffffUL) != 64 ||
        __builtin_stdc_bit_width(0x0000000000000100ULL) != 9;
}
#elif BUSTER_CASE == 12
int main(void)
{
    return __builtin_stdc_bit_floor((unsigned char)0) != 0 ||
        __builtin_stdc_bit_floor((unsigned char)0xff) != 0x80 ||
        __builtin_stdc_bit_floor((unsigned short)0x0123) != 0x0100 ||
        __builtin_stdc_bit_floor(0xffffffffU) != 0x80000000U ||
        __builtin_stdc_bit_floor(0xffffffffffffffffUL) != 0x8000000000000000UL ||
        __builtin_stdc_bit_floor(0xffffffffffffffffULL) != 0x8000000000000000ULL;
}
#elif BUSTER_CASE == 13
int main(void)
{
    return __builtin_stdc_bit_ceil((unsigned char)0) != 1 ||
        __builtin_stdc_bit_ceil((unsigned char)0x41) != 0x80 ||
        __builtin_stdc_bit_ceil((unsigned short)0x0101) != 0x0200 ||
        __builtin_stdc_bit_ceil(0x40000001U) != 0x80000000U ||
        __builtin_stdc_bit_ceil(0x8000000000000000UL) != 0x8000000000000000UL ||
        __builtin_stdc_bit_ceil(0x8000000000000000ULL) != 0x8000000000000000ULL;
}
#elif BUSTER_CASE == 14
int main(void)
{
    return __builtin_stdc_has_single_bit((unsigned char)0) != 0 ||
        !__builtin_stdc_has_single_bit((unsigned char)0x80) ||
        __builtin_stdc_has_single_bit((unsigned short)0x0003) != 0 ||
        __builtin_stdc_has_single_bit(0xffffffffU) != 0 ||
        !__builtin_stdc_has_single_bit(0x8000000000000000UL) ||
        !__builtin_stdc_has_single_bit(0x8000000000000000ULL);
}
#elif BUSTER_CASE == 15
int main(void)
{
    return _Generic(__builtin_stdc_bit_floor((unsigned char)0x81), unsigned char: 1, default: 0) != 1 ||
        _Generic(__builtin_stdc_bit_ceil((unsigned char)0x41), unsigned char: 1, default: 0) != 1 ||
        _Generic(__builtin_stdc_bit_floor((unsigned short)0x8001), unsigned short: 1, default: 0) != 1 ||
        _Generic(__builtin_stdc_bit_ceil(0x40000001U), unsigned int: 1, default: 0) != 1 ||
        _Generic(__builtin_stdc_bit_floor(0x8000000000000001UL), unsigned long: 1, default: 0) != 1 ||
        _Generic(__builtin_stdc_bit_ceil(0x8000000000000000ULL), unsigned long long: 1, default: 0) != 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile unsigned char c = 0x7f;
    volatile unsigned short s = 1;
    volatile unsigned long long q = 3;
    return __builtin_stdc_count_zeros((unsigned char)(c++)) != 1 || c != 0x80 ||
        __builtin_stdc_leading_zeros((unsigned short)(s++)) != 15 || s != 2 ||
        __builtin_stdc_bit_ceil(q++) != 4ULL || q != 4ULL;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
