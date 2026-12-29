// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Sixteen independent ISO C11 freestanding-header controls for #6739; select one with BUSTER_CASE=1..16.

#if !defined(EXPECTED_HOSTED) || !defined(__STDC_HOSTED__)
#error Missing environment indicator
#elif __STDC_HOSTED__ != EXPECTED_HOSTED
#error Wrong value of __STDC_HOSTED__
#endif

#if !defined(BUSTER_CASE)
#error "Define BUSTER_CASE to an integer from 1 to 16"
#elif BUSTER_CASE == 1
#include <float.h>
_Static_assert(FLT_RADIX == 2 && FLT_MANT_DIG == 24 && DBL_MANT_DIG == 53 && LDBL_MANT_DIG == 64, "mantissa");
_Static_assert(FLT_DIG == 6 && DBL_DIG == 15 && LDBL_DIG == 18 && DECIMAL_DIG == 21, "digits");
_Static_assert(FLT_DECIMAL_DIG == 9 && DBL_DECIMAL_DIG == 17 && LDBL_DECIMAL_DIG == 21, "decimal-digits");
_Static_assert(FLT_MIN_EXP == -125 && DBL_MIN_EXP == -1021 && LDBL_MIN_EXP == -16381 && FLT_MAX_EXP == 128 && DBL_MAX_EXP == 1024 && LDBL_MAX_EXP == 16384, "exponents");
_Static_assert(FLT_MIN_10_EXP == -37 && DBL_MIN_10_EXP == -307 && LDBL_MIN_10_EXP == -4931 && FLT_MAX_10_EXP == 38 && DBL_MAX_10_EXP == 308 && LDBL_MAX_10_EXP == 4932, "decimal-exponents");
_Static_assert(sizeof(float) == 4 && sizeof(double) == 8 && sizeof(long double) == 16, "sizes");
_Static_assert(_Generic((float)0, float: 1, default: 0) && _Generic((double)0, double: 1, default: 0) && _Generic((long double)0, long double: 1, default: 0), "types");
int main(void)
{
    return !(FLT_MAX > 1.0f && DBL_MAX > 1.0 && LDBL_MAX > 1.0L && FLT_MIN > 0.0f && DBL_MIN > 0.0 && LDBL_MIN > 0.0L && FLT_EPSILON > 0.0f && DBL_EPSILON > 0.0 && LDBL_EPSILON > 0.0L && FLT_TRUE_MIN > 0.0f && DBL_TRUE_MIN > 0.0 && LDBL_TRUE_MIN > 0.0L && FLT_ROUNDS >= -1 && FLT_ROUNDS <= 3 && FLT_EVAL_METHOD >= -1 && FLT_EVAL_METHOD <= 2);
}
#elif BUSTER_CASE == 2
#include <iso646.h>
_Static_assert((1 and 1) == 1 && (0 or 1) == 1 && (1 not_eq 0) == 1 && (not 0) == 1, "logical");
_Static_assert((7 bitand 3) == 3 && (4 bitor 1) == 5 && (5 xor 1) == 4 && (compl 0) == -1, "bitwise");
int main(void)
{
    int v = 6;
    v and_eq 3;
    v or_eq 8;
    v xor_eq 1;
    return v != 11;
}
#elif BUSTER_CASE == 3
#include <limits.h>
_Static_assert(CHAR_BIT == 8 && MB_LEN_MAX >= 1, "byte");
_Static_assert(SCHAR_MIN == -128 && SCHAR_MAX == 127 && UCHAR_MAX == 255, "schar");
_Static_assert(SHRT_MIN == -32768 && SHRT_MAX == 32767 && USHRT_MAX == 65535, "short");
_Static_assert(INT_MIN == -2147483647 - 1 && INT_MAX == 2147483647 && UINT_MAX == 4294967295U, "int");
_Static_assert(LONG_MIN == -9223372036854775807L - 1 && LONG_MAX == 9223372036854775807L && ULONG_MAX == 18446744073709551615UL, "long");
_Static_assert(LLONG_MIN == -9223372036854775807LL - 1 && LLONG_MAX == 9223372036854775807LL && ULLONG_MAX == 18446744073709551615ULL, "long long");
_Static_assert((CHAR_MIN == 0 && CHAR_MAX == UCHAR_MAX) || (CHAR_MIN == SCHAR_MIN && CHAR_MAX == SCHAR_MAX), "char range");
int main(void)
{
    return !(sizeof(short) == 2 && sizeof(int) == 4 && sizeof(long) == 8 && sizeof(long long) == 8 && CHAR_BIT == 8);
}
#elif BUSTER_CASE == 4
#include <stdalign.h>
_Static_assert(__alignas_is_defined == 1 && __alignof_is_defined == 1, "defined");
_Static_assert(alignof(char) == 1 && alignof(short) == 2 && alignof(int) == 4 && alignof(long) == 8, "scalar align");
_Static_assert(alignof(long long) == 8 && alignof(float) == 4 && alignof(double) == 8 && alignof(long double) == 16 && alignof(void *) == 8, "more align");
int main(void)
{
    alignas(16) char bytes[16];
    bytes[0] = 7;
    return ((unsigned long)bytes & 15ul) != 0 || bytes[0] != 7;
}
#elif BUSTER_CASE == 5
#include <stdarg.h>
static int promoted(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    int ok = va_arg(ap, int) == 65 && va_arg(ap, int) == 255 && va_arg(ap, int) == -7 && va_arg(ap, int) == 1 && va_arg(ap, double) == 0.5;
    va_end(ap);
    return n == 5 && ok;
}
int main(void)
{
    return !promoted(5, (char)65, (unsigned char)255, (short)-7, (_Bool)1, 0.5f);
}
#elif BUSTER_CASE == 6
#include <stdarg.h>
static int copied(int n, ...)
{
    va_list ap;
    va_list copy;
    va_start(ap, n);
    int a = va_arg(ap, int);
    va_copy(copy, ap);
    int b = va_arg(ap, int);
    int c = va_arg(copy, int);
    va_end(ap);
    va_end(copy);
    return n == 2 && a == 41 && b == 9 && c == 9;
}
int main(void)
{
    return !copied(2, 41, 9);
}
#elif BUSTER_CASE == 7
#include <stdbool.h>
_Static_assert(__bool_true_false_are_defined == 1 && true == 1 && false == 0, "macros");
_Static_assert(_Generic((bool)0, _Bool: 1, default: 0) == 1 && sizeof(bool) == 1 && _Alignof(bool) == 1, "type");
int main(void)
{
    bool zero = (bool)0;
    bool one = (bool)42;
    bool neg = (bool)-1;
    return !(zero == 0 && one == 1 && neg == 1 && (bool)0.5 == 1 && !false && true);
}
#elif BUSTER_CASE == 8
#include <stddef.h>
struct Layout
{
    char tag;
    long value;
};
_Static_assert(offsetof(struct Layout, value) == 8 && sizeof(struct Layout) == 16, "layout");
_Static_assert(_Generic((size_t)0, unsigned long: 1, default: 0) == 1 && _Generic((ptrdiff_t)0, long: 1, default: 0) == 1, "size types");
_Static_assert(_Generic((wchar_t)0, int: 1, default: 0) == 1 && _Alignof(max_align_t) == 16, "wchar and max align");
int main(void)
{
    void *p = NULL;
    return !(p == (void *)0 && sizeof(size_t) == 8 && sizeof(ptrdiff_t) == 8 && sizeof(wchar_t) == 4 && offsetof(struct Layout, value) == 8 && sizeof(struct Layout) == 16 && _Alignof(max_align_t) == 16);
}
#elif BUSTER_CASE == 9
#include <stdint.h>
_Static_assert(sizeof(int8_t) == 1 && sizeof(uint8_t) == 1 && sizeof(int16_t) == 2 && sizeof(uint16_t) == 2, "8/16 sizes");
_Static_assert(sizeof(int32_t) == 4 && sizeof(uint32_t) == 4 && sizeof(int64_t) == 8 && sizeof(uint64_t) == 8, "32/64 sizes");
_Static_assert(sizeof(int_least8_t) >= 1 && sizeof(uint_least8_t) >= 1 && sizeof(int_least16_t) >= 2 && sizeof(uint_least16_t) >= 2, "8/16 least");
_Static_assert(sizeof(int_least32_t) >= 4 && sizeof(uint_least32_t) >= 4 && sizeof(int_least64_t) >= 8 && sizeof(uint_least64_t) >= 8, "32/64 least");
_Static_assert(sizeof(int_fast8_t) >= 1 && sizeof(uint_fast8_t) >= 1 && sizeof(int_fast16_t) >= 2 && sizeof(uint_fast16_t) >= 2, "8/16 fast");
_Static_assert(sizeof(int_fast32_t) >= 4 && sizeof(uint_fast32_t) >= 4 && sizeof(int_fast64_t) >= 8 && sizeof(uint_fast64_t) >= 8, "32/64 fast");
_Static_assert(sizeof(intmax_t) >= 8 && sizeof(uintmax_t) >= 8, "max widths");
_Static_assert(_Generic((int8_t)0, signed char: 1, default: 0) && _Generic((uint8_t)0, unsigned char: 1, default: 0) && _Generic((int16_t)0, short: 1, default: 0) && _Generic((uint16_t)0, unsigned short: 1, default: 0), "8/16 types");
_Static_assert(_Generic((int32_t)0, int: 1, default: 0) && _Generic((uint32_t)0, unsigned int: 1, default: 0) && _Generic((int64_t)0, long: 1, long long: 1, default: 0) && _Generic((uint64_t)0, unsigned long: 1, unsigned long long: 1, default: 0), "32/64 types");
_Static_assert(_Generic((intmax_t)0, long: 1, long long: 1, default: 0) && _Generic((uintmax_t)0, unsigned long: 1, unsigned long long: 1, default: 0), "max types");
_Static_assert(_Generic((int_least16_t)0, signed char: 1, short: 1, int: 1, long: 1, long long: 1, default: 0) && _Generic((uint_fast64_t)0, unsigned char: 1, unsigned short: 1, unsigned int: 1, unsigned long: 1, unsigned long long: 1, default: 0), "least/fast signedness");
int main(void)
{
    return !(_Generic((uint_least32_t)0, unsigned char: 1, unsigned short: 1, unsigned int: 1, unsigned long: 1, unsigned long long: 1, default: 0) && sizeof(uint_fast16_t) >= 2 && sizeof(uint_fast32_t) >= 4 && sizeof(uintmax_t) == 8);
}
#elif BUSTER_CASE == 10
#include <stdint.h>
_Static_assert(INT8_MIN == -128 && INT8_MAX == 127 && UINT8_MAX == 255, "int8 limits");
_Static_assert(INT16_MIN == -32768 && INT16_MAX == 32767 && UINT16_MAX == 65535, "int16 limits");
_Static_assert(INT32_MIN == -2147483647 - 1 && INT32_MAX == 2147483647 && UINT32_MAX == 4294967295U, "int32 limits");
_Static_assert(INT64_MIN == -9223372036854775807L - 1 && INT64_MAX == 9223372036854775807L && UINT64_MAX == 18446744073709551615UL, "int64 limits");
_Static_assert(INT_LEAST8_MAX >= INT8_MAX && INT_LEAST16_MAX >= INT16_MAX && INT_LEAST32_MAX >= INT32_MAX && INT_LEAST64_MAX >= INT64_MAX, "least limits");
_Static_assert(UINT_LEAST8_MAX >= UINT8_MAX && UINT_LEAST16_MAX >= UINT16_MAX && UINT_LEAST32_MAX >= UINT32_MAX && UINT_LEAST64_MAX >= UINT64_MAX, "unsigned least limits");
_Static_assert(INT_FAST8_MAX >= INT8_MAX && INT_FAST16_MAX >= INT16_MAX && INT_FAST32_MAX >= INT32_MAX && INT_FAST64_MAX >= INT64_MAX, "fast limits");
_Static_assert(UINT_FAST8_MAX >= UINT8_MAX && UINT_FAST16_MAX >= UINT16_MAX && UINT_FAST32_MAX >= UINT32_MAX && UINT_FAST64_MAX >= UINT64_MAX, "unsigned fast limits");
_Static_assert(INTMAX_MIN <= INT64_MIN && INTMAX_MAX >= INT64_MAX && UINTMAX_MAX >= UINT64_MAX, "max limits");
_Static_assert(PTRDIFF_MIN == -9223372036854775807L - 1 && PTRDIFF_MAX == 9223372036854775807L && SIZE_MAX == 18446744073709551615UL && WCHAR_MIN == -2147483647 - 1 && WCHAR_MAX == 2147483647, "other limits");
_Static_assert(INT8_C(127) == INT8_MAX && UINT8_C(255) == UINT8_MAX && INT16_C(32767) == INT16_MAX && UINT16_C(65535) == UINT16_MAX, "8/16 constants");
_Static_assert(INT32_C(2147483647) == INT32_MAX && UINT32_C(4294967295) == UINT32_MAX && INT64_C(9223372036854775807) == INT64_MAX && UINT64_C(18446744073709551615) == UINT64_MAX, "32/64 constants");
_Static_assert(INTMAX_C(9223372036854775807) >= INT64_MAX && UINTMAX_C(18446744073709551615) >= UINT64_MAX, "max constants");
int main(void)
{
    return !(INT8_MAX == 127 && INT_LEAST64_MAX >= INT64_MAX && INTMAX_MAX >= INT64_MAX && UINTMAX_MAX >= UINT64_MAX && SIZE_MAX == 18446744073709551615UL && PTRDIFF_MAX == 9223372036854775807L && WCHAR_MAX == 2147483647 && INT32_C(7) == 7 && UINT64_C(9) == 9 && _Generic((UINT64_C(1)), unsigned long: 1, unsigned long long: 1, default: 0));
}
#elif BUSTER_CASE == 11
#include <stdnoreturn.h>
static noreturn void halt_forever(void)
{
    for (;;)
    {
    }
}
int main(void)
{
    void (*volatile fn)(void) = halt_forever;
    return fn == 0;
}
#elif BUSTER_CASE == 12
#include <stdalign.h>
#include <stddef.h>
_Static_assert(alignof(max_align_t) >= alignof(long double) && alignof(max_align_t) >= alignof(void *), "max align");
_Static_assert(sizeof(max_align_t) % alignof(max_align_t) == 0, "size multiple");
int main(void)
{
    alignas(max_align_t) char storage[sizeof(max_align_t)];
    storage[0] = 7;
    return ((unsigned long)storage % alignof(max_align_t)) != 0 || storage[0] != 7;
}
#elif BUSTER_CASE == 13
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
_Static_assert(INT8_MIN == SCHAR_MIN && INT8_MAX == SCHAR_MAX && UINT8_MAX == UCHAR_MAX, "8 bounds");
_Static_assert(INT16_MIN == SHRT_MIN && INT16_MAX == SHRT_MAX && UINT16_MAX == USHRT_MAX, "16 bounds");
_Static_assert(INT32_MIN == INT_MIN && INT32_MAX == INT_MAX && UINT32_MAX == UINT_MAX, "32 bounds");
_Static_assert(INT64_MIN == LONG_MIN && INT64_MAX == LONG_MAX && UINT64_MAX == ULONG_MAX, "64 bounds");
_Static_assert(INTMAX_MIN <= LLONG_MIN && INTMAX_MAX >= LLONG_MAX && UINTMAX_MAX >= ULLONG_MAX, "max bounds");
_Static_assert(PTRDIFF_MIN == LONG_MIN && PTRDIFF_MAX == LONG_MAX && SIZE_MAX == ULONG_MAX, "size bounds");
int main(void)
{
    return !(sizeof(size_t) == 8 && sizeof(ptrdiff_t) == 8 && INT32_MAX == 2147483647 && INT64_MAX == LONG_MAX && INTMAX_MAX >= INT64_MAX && UINTMAX_MAX >= ULLONG_MAX && SIZE_MAX == ~(size_t)0 && PTRDIFF_MIN == LONG_MIN);
}
#elif BUSTER_CASE == 14
#include <stdarg.h>
static int wide(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    int ok = va_arg(ap, long double) == 1.5L && va_arg(ap, unsigned long) == 18446744073709551615UL && va_arg(ap, const char *)[0] == 'x';
    va_end(ap);
    return n == 3 && ok;
}
int main(void)
{
    return !wide(3, 1.5L, 18446744073709551615UL, (const char *)"x");
}
#elif BUSTER_CASE == 15
#include <float.h>
#include <iso646.h>
#include <limits.h>
#include <stdalign.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdnoreturn.h>
extern noreturn void suite_stop(void);
_Static_assert(FLT_RADIX == 2 && CHAR_BIT == 8 && __alignas_is_defined == 1 && __alignof_is_defined == 1 && __bool_true_false_are_defined == 1, "suite macros");
_Static_assert(_Generic((bool)0, _Bool: 1, default: 0) && _Generic((int32_t)0, int: 1, default: 0) && sizeof(va_list) > 0 && alignof(max_align_t) >= alignof(long double), "suite types");
int main(void)
{
    return !(true and not false) || NULL != (void *)0 || INT32_C(7) != 7 || (int)sizeof(va_list) < 1;
}
#elif BUSTER_CASE == 16
#include <stddef.h>
#include <stdint.h>
struct Mixed
{
    uint8_t first;
    uint64_t second;
};
_Static_assert(offsetof(struct Mixed, second) == 8 && sizeof(struct Mixed) == 16 && _Alignof(struct Mixed) == 8, "layout");
_Static_assert(_Generic((uint64_t)0, unsigned long: 1, unsigned long long: 1, default: 0) && _Generic((UINT64_C(1)), unsigned long: 1, unsigned long long: 1, default: 0), "u64");
int main(void)
{
    struct Mixed value;
    unsigned char *bytes = (unsigned char *)&value.second;
    value.first = 0x12;
    value.second = UINT64_C(0x1122334455667788);
    return value.first != 0x12 || value.second != UINT64_C(0x1122334455667788) || bytes[0] != 0x88 || bytes[7] != 0x11;
}
#else
#error "BUSTER_CASE must be an integer from 1 to 16"
#endif
