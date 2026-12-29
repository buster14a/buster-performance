// C23 <stdbit.h> on Linux LP64. The caller supplies volatile input 8.
#include <stdbit.h>
#if __STDC_VERSION_STDBIT_H__ != 202311L
#error "header version mismatch"
#endif
#if __STDC_ENDIAN_NATIVE__ != __STDC_ENDIAN_LITTLE__ || __STDC_ENDIAN_LITTLE__ == __STDC_ENDIAN_BIG__
#error "endian constants mismatch"
#endif
#define TYPE(expr, expected) _Generic((expr), expected: 1, default: 0)
#define CHECK(g, f, input, result, want) do { \
    *out++ = TYPE(g(v), result); \
    *out++ = TYPE(f(v), result); \
    *out++ = TYPE(&(f), result (*)(input)); \
    *out++ = g(v) == (want); \
    *out++ = f(v) == (want); \
    *out++ = (f)(v) == (want); \
} while (0)

void check_uc(unsigned char *out, volatile unsigned char *src)
{
    unsigned char v = *src;
    CHECK(stdc_leading_zeros, stdc_leading_zeros_uc, unsigned char, unsigned int, 4);
    CHECK(stdc_leading_ones, stdc_leading_ones_uc, unsigned char, unsigned int, 0);
    CHECK(stdc_trailing_zeros, stdc_trailing_zeros_uc, unsigned char, unsigned int, 3);
    CHECK(stdc_trailing_ones, stdc_trailing_ones_uc, unsigned char, unsigned int, 0);
    CHECK(stdc_first_leading_zero, stdc_first_leading_zero_uc, unsigned char, unsigned int, 1);
    CHECK(stdc_first_leading_one, stdc_first_leading_one_uc, unsigned char, unsigned int, 5);
    CHECK(stdc_first_trailing_zero, stdc_first_trailing_zero_uc, unsigned char, unsigned int, 1);
    CHECK(stdc_first_trailing_one, stdc_first_trailing_one_uc, unsigned char, unsigned int, 4);
    CHECK(stdc_count_zeros, stdc_count_zeros_uc, unsigned char, unsigned int, 7);
    CHECK(stdc_count_ones, stdc_count_ones_uc, unsigned char, unsigned int, 1);
    CHECK(stdc_has_single_bit, stdc_has_single_bit_uc, unsigned char, _Bool, 1);
    CHECK(stdc_bit_width, stdc_bit_width_uc, unsigned char, unsigned int, 4);
    CHECK(stdc_bit_floor, stdc_bit_floor_uc, unsigned char, unsigned char, 8);
    CHECK(stdc_bit_ceil, stdc_bit_ceil_uc, unsigned char, unsigned char, 8);
}

void check_us(unsigned char *out, volatile unsigned short *src)
{
    unsigned short v = *src;
    CHECK(stdc_leading_zeros, stdc_leading_zeros_us, unsigned short, unsigned int, 12);
    CHECK(stdc_leading_ones, stdc_leading_ones_us, unsigned short, unsigned int, 0);
    CHECK(stdc_trailing_zeros, stdc_trailing_zeros_us, unsigned short, unsigned int, 3);
    CHECK(stdc_trailing_ones, stdc_trailing_ones_us, unsigned short, unsigned int, 0);
    CHECK(stdc_first_leading_zero, stdc_first_leading_zero_us, unsigned short, unsigned int, 1);
    CHECK(stdc_first_leading_one, stdc_first_leading_one_us, unsigned short, unsigned int, 13);
    CHECK(stdc_first_trailing_zero, stdc_first_trailing_zero_us, unsigned short, unsigned int, 1);
    CHECK(stdc_first_trailing_one, stdc_first_trailing_one_us, unsigned short, unsigned int, 4);
    CHECK(stdc_count_zeros, stdc_count_zeros_us, unsigned short, unsigned int, 15);
    CHECK(stdc_count_ones, stdc_count_ones_us, unsigned short, unsigned int, 1);
    CHECK(stdc_has_single_bit, stdc_has_single_bit_us, unsigned short, _Bool, 1);
    CHECK(stdc_bit_width, stdc_bit_width_us, unsigned short, unsigned int, 4);
    CHECK(stdc_bit_floor, stdc_bit_floor_us, unsigned short, unsigned short, 8);
    CHECK(stdc_bit_ceil, stdc_bit_ceil_us, unsigned short, unsigned short, 8);
}

void check_ui(unsigned char *out, volatile unsigned int *src)
{
    unsigned int v = *src;
    CHECK(stdc_leading_zeros, stdc_leading_zeros_ui, unsigned int, unsigned int, 28);
    CHECK(stdc_leading_ones, stdc_leading_ones_ui, unsigned int, unsigned int, 0);
    CHECK(stdc_trailing_zeros, stdc_trailing_zeros_ui, unsigned int, unsigned int, 3);
    CHECK(stdc_trailing_ones, stdc_trailing_ones_ui, unsigned int, unsigned int, 0);
    CHECK(stdc_first_leading_zero, stdc_first_leading_zero_ui, unsigned int, unsigned int, 1);
    CHECK(stdc_first_leading_one, stdc_first_leading_one_ui, unsigned int, unsigned int, 29);
    CHECK(stdc_first_trailing_zero, stdc_first_trailing_zero_ui, unsigned int, unsigned int, 1);
    CHECK(stdc_first_trailing_one, stdc_first_trailing_one_ui, unsigned int, unsigned int, 4);
    CHECK(stdc_count_zeros, stdc_count_zeros_ui, unsigned int, unsigned int, 31);
    CHECK(stdc_count_ones, stdc_count_ones_ui, unsigned int, unsigned int, 1);
    CHECK(stdc_has_single_bit, stdc_has_single_bit_ui, unsigned int, _Bool, 1);
    CHECK(stdc_bit_width, stdc_bit_width_ui, unsigned int, unsigned int, 4);
    CHECK(stdc_bit_floor, stdc_bit_floor_ui, unsigned int, unsigned int, 8);
    CHECK(stdc_bit_ceil, stdc_bit_ceil_ui, unsigned int, unsigned int, 8);
}

void check_ul(unsigned char *out, volatile unsigned long *src)
{
    unsigned long v = *src;
    CHECK(stdc_leading_zeros, stdc_leading_zeros_ul, unsigned long, unsigned int, 60);
    CHECK(stdc_leading_ones, stdc_leading_ones_ul, unsigned long, unsigned int, 0);
    CHECK(stdc_trailing_zeros, stdc_trailing_zeros_ul, unsigned long, unsigned int, 3);
    CHECK(stdc_trailing_ones, stdc_trailing_ones_ul, unsigned long, unsigned int, 0);
    CHECK(stdc_first_leading_zero, stdc_first_leading_zero_ul, unsigned long, unsigned int, 1);
    CHECK(stdc_first_leading_one, stdc_first_leading_one_ul, unsigned long, unsigned int, 61);
    CHECK(stdc_first_trailing_zero, stdc_first_trailing_zero_ul, unsigned long, unsigned int, 1);
    CHECK(stdc_first_trailing_one, stdc_first_trailing_one_ul, unsigned long, unsigned int, 4);
    CHECK(stdc_count_zeros, stdc_count_zeros_ul, unsigned long, unsigned int, 63);
    CHECK(stdc_count_ones, stdc_count_ones_ul, unsigned long, unsigned int, 1);
    CHECK(stdc_has_single_bit, stdc_has_single_bit_ul, unsigned long, _Bool, 1);
    CHECK(stdc_bit_width, stdc_bit_width_ul, unsigned long, unsigned int, 4);
    CHECK(stdc_bit_floor, stdc_bit_floor_ul, unsigned long, unsigned long, 8);
    CHECK(stdc_bit_ceil, stdc_bit_ceil_ul, unsigned long, unsigned long, 8);
}

void check_ull(unsigned char *out, volatile unsigned long long *src)
{
    unsigned long long v = *src;
    CHECK(stdc_leading_zeros, stdc_leading_zeros_ull, unsigned long long, unsigned int, 60);
    CHECK(stdc_leading_ones, stdc_leading_ones_ull, unsigned long long, unsigned int, 0);
    CHECK(stdc_trailing_zeros, stdc_trailing_zeros_ull, unsigned long long, unsigned int, 3);
    CHECK(stdc_trailing_ones, stdc_trailing_ones_ull, unsigned long long, unsigned int, 0);
    CHECK(stdc_first_leading_zero, stdc_first_leading_zero_ull, unsigned long long, unsigned int, 1);
    CHECK(stdc_first_leading_one, stdc_first_leading_one_ull, unsigned long long, unsigned int, 61);
    CHECK(stdc_first_trailing_zero, stdc_first_trailing_zero_ull, unsigned long long, unsigned int, 1);
    CHECK(stdc_first_trailing_one, stdc_first_trailing_one_ull, unsigned long long, unsigned int, 4);
    CHECK(stdc_count_zeros, stdc_count_zeros_ull, unsigned long long, unsigned int, 63);
    CHECK(stdc_count_ones, stdc_count_ones_ull, unsigned long long, unsigned int, 1);
    CHECK(stdc_has_single_bit, stdc_has_single_bit_ull, unsigned long long, _Bool, 1);
    CHECK(stdc_bit_width, stdc_bit_width_ull, unsigned long long, unsigned int, 4);
    CHECK(stdc_bit_floor, stdc_bit_floor_ull, unsigned long long, unsigned long long, 8);
    CHECK(stdc_bit_ceil, stdc_bit_ceil_ull, unsigned long long, unsigned long long, 8);
}
