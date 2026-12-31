// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* C17 plus GCC/Clang stdc rotate builtins; compile with -DBUSTER_CASE=1..16. */

#if BUSTER_CASE == 1
int main(void)
{
    const unsigned char x = 0x81u;
    const unsigned char a = __builtin_stdc_rotate_left(x, (unsigned char)17);
    const unsigned char b = __builtin_stdc_rotate_left(x, (unsigned char)8);
    const unsigned char c = __builtin_stdc_rotate_left(x, (unsigned char)0);
    const int good = a == 0x03 && b == x && c == x;
    const int typed = _Generic(__builtin_stdc_rotate_left(x, (unsigned char)1), unsigned char: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 2
int main(void)
{
    const unsigned char x = 0x81u;
    const unsigned char a = __builtin_stdc_rotate_right(x, (unsigned char)10);
    const unsigned char b = __builtin_stdc_rotate_right(x, (unsigned char)8);
    const unsigned char c = __builtin_stdc_rotate_right(x, (unsigned char)0);
    const int good = a == 0x60 && b == x && c == x;
    const int typed = _Generic(__builtin_stdc_rotate_right(x, (unsigned char)1), unsigned char: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 3
int main(void)
{
    const unsigned short x = 0x8001u;
    const unsigned short a = __builtin_stdc_rotate_left(x, (unsigned short)19);
    const unsigned short b = __builtin_stdc_rotate_left(x, (unsigned short)16);
    const unsigned short c = __builtin_stdc_rotate_left(x, (unsigned short)0);
    const int good = a == 0x000c && b == x && c == x;
    const int typed = _Generic(__builtin_stdc_rotate_left(x, (unsigned short)1), unsigned short: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 4
int main(void)
{
    const unsigned short x = 0x8001u;
    const unsigned short a = __builtin_stdc_rotate_right(x, (unsigned short)19);
    const unsigned short b = __builtin_stdc_rotate_right(x, (unsigned short)16);
    const unsigned short c = __builtin_stdc_rotate_right(x, (unsigned short)0);
    const int good = a == 0x3000 && b == x && c == x;
    const int typed = _Generic(__builtin_stdc_rotate_right(x, (unsigned short)1), unsigned short: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 5
int main(void)
{
    const unsigned int x = 0x80000001u;
    const unsigned int a = __builtin_stdc_rotate_left(x, 37u);
    const unsigned int b = __builtin_stdc_rotate_left(x, 32u);
    const unsigned int c = __builtin_stdc_rotate_left(x, 0u);
    const int good = a == 0x30u && b == x && c == x;
    const int typed = _Generic(__builtin_stdc_rotate_left(x, 1u), unsigned int: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 6
int main(void)
{
    const unsigned int x = 0x80000001u;
    const unsigned int a = __builtin_stdc_rotate_right(x, 37u);
    const unsigned int b = __builtin_stdc_rotate_right(x, 32u);
    const unsigned int c = __builtin_stdc_rotate_right(x, 0u);
    const int good = a == 0x0c000000u && b == x && c == x;
    const int typed = _Generic(__builtin_stdc_rotate_right(x, 1u), unsigned int: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 7
int main(void)
{
    const unsigned long x = 0x8000000000000001UL;
    const unsigned long a = __builtin_stdc_rotate_left(x, 69UL);
    const unsigned long b = __builtin_stdc_rotate_left(x, 64UL);
    const unsigned long c = __builtin_stdc_rotate_left(x, 0UL);
    const int good = a == 0x30UL && b == x && c == x;
    const int typed = _Generic(__builtin_stdc_rotate_left(x, 1UL), unsigned long: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 8
int main(void)
{
    const unsigned long x = 0x8000000000000001UL;
    const unsigned long a = __builtin_stdc_rotate_right(x, 69UL);
    const unsigned long b = __builtin_stdc_rotate_right(x, 64UL);
    const unsigned long c = __builtin_stdc_rotate_right(x, 0UL);
    const int good = a == 0x0c00000000000000UL && b == x && c == x;
    const int typed = _Generic(__builtin_stdc_rotate_right(x, 1UL), unsigned long: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 9
int main(void)
{
    const unsigned long long x = 0x8000000000000001ULL;
    const unsigned long long a = __builtin_stdc_rotate_left(x, 71ULL);
    const unsigned long long b = __builtin_stdc_rotate_left(x, 64ULL);
    const unsigned long long c = __builtin_stdc_rotate_left(x, 0ULL);
    const int good = a == 0xc0ULL && b == x && c == x;
    const int typed = _Generic(__builtin_stdc_rotate_left(x, 1ULL), unsigned long long: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 10
int main(void)
{
    const unsigned long long x = 0x8000000000000001ULL;
    const unsigned long long a = __builtin_stdc_rotate_right(x, 71ULL);
    const unsigned long long b = __builtin_stdc_rotate_right(x, 64ULL);
    const unsigned long long c = __builtin_stdc_rotate_right(x, 0ULL);
    const int good = a == 0x0300000000000000ULL && b == x && c == x;
    const int typed = _Generic(__builtin_stdc_rotate_right(x, 1ULL), unsigned long long: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile unsigned char value = 0x81u;
    volatile unsigned char count = 9u;
    const unsigned char result = __builtin_stdc_rotate_left(value, count);
    const int good = result == 0x03;
    const int typed = _Generic(__builtin_stdc_rotate_left(value, count), unsigned char: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile unsigned long long value = 0x8000000000000001ULL;
    volatile unsigned long long count = 71ULL;
    const unsigned long long result = __builtin_stdc_rotate_right(value, count);
    const int good = result == 0x0300000000000000ULL;
    const int typed = _Generic(__builtin_stdc_rotate_right(value, count), unsigned long long: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 13
int main(void)
{
    int value_calls = 0, count_calls = 0;
    unsigned int value = 0x80000001u, count = 37u;
    const unsigned int result = __builtin_stdc_rotate_left((value_calls++, value), (count_calls++, count));
    const int good = value_calls == 1 && count_calls == 1 && result == 0x30u;
    const int typed = _Generic(__builtin_stdc_rotate_left(value, count), unsigned int: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 14
int main(void)
{
    int value_calls = 0, count_calls = 0;
    unsigned short value = 0x8001u, count = 19u;
    const unsigned short result = __builtin_stdc_rotate_right((value_calls++, value), (count_calls++, count));
    const int good = value_calls == 1 && count_calls == 1 && result == 0x3000;
    const int typed = _Generic(__builtin_stdc_rotate_right(value, count), unsigned short: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 15
int main(void)
{
    const unsigned char x8 = 0x81u;
    const unsigned short x16 = 0x8001u;
    const unsigned char l = __builtin_stdc_rotate_left(x8, (unsigned char)255);
    const unsigned short r = __builtin_stdc_rotate_right(x16, (unsigned short)65535);
    const int good = l == 0xc0 && r == 0x0003;
    const int typed = _Generic(__builtin_stdc_rotate_left(x8, (unsigned char)1), unsigned char: 1, default: 0) && _Generic(__builtin_stdc_rotate_right(x16, (unsigned short)1), unsigned short: 1, default: 0);
    return !(good && typed);
}
#elif BUSTER_CASE == 16
int main(void)
{
    int value_calls = 0, count_calls = 0;
    volatile unsigned long value = 0x8000000000000001UL, count = 69UL;
    const unsigned long result = __builtin_stdc_rotate_right((value_calls++, value), (count_calls++, count));
    const int good = value_calls == 1 && count_calls == 1 && result == 0x0c00000000000000UL;
    const int typed = _Generic(__builtin_stdc_rotate_right(value, count), unsigned long: 1, default: 0);
    return !(good && typed);
}
#else
#error "BUSTER_CASE must select 1 through 16"
#endif
