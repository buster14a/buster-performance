// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// ISO C17 freestanding macro/value/type conformances for #6739: compile with -DBUSTER_CASE=1..16.
#if !defined(EXPECTED_HOSTED) || !defined(__STDC_HOSTED__)
#error Missing environment indicator
#elif __STDC_HOSTED__ != EXPECTED_HOSTED
#error Wrong value of __STDC_HOSTED__
#endif

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to 1..16"
#elif BUSTER_CASE == 1
#include <limits.h>
#if CHAR_BIT != 8 || MB_LEN_MAX < 1 || SCHAR_MIN != -128 || SCHAR_MAX != 127 || UCHAR_MAX != 255
#error "char limits in #if"
#endif
#if (CHAR_MIN != SCHAR_MIN && CHAR_MIN != 0) || (CHAR_MAX != SCHAR_MAX && CHAR_MAX != UCHAR_MAX) \
    || SHRT_MIN != -32768 || SHRT_MAX != 32767 || USHRT_MAX != 65535 \
    || 1 - SCHAR_MIN != 129 || 1 - SHRT_MIN != 32769
#error "small limits in #if"
#endif
int main(void) { return !(CHAR_BIT == 8 && SCHAR_MIN == -128 && UCHAR_MAX == 255 && SHRT_MIN == -32768 && USHRT_MAX == 65535); }
#elif BUSTER_CASE == 2
#include <limits.h>
#if INT_MIN != -2147483647 - 1 || INT_MAX != 2147483647 || UINT_MAX != 4294967295U \
    || LONG_MIN != -9223372036854775807L - 1 || LONG_MAX != 9223372036854775807L \
    || ULONG_MAX != 18446744073709551615UL || LLONG_MIN != -9223372036854775807LL - 1 \
    || LLONG_MAX != 9223372036854775807LL || ULLONG_MAX != 18446744073709551615ULL \
    || 1 - INT_MIN != 2147483649 || 1 + UINT_MAX != 4294967296U
#error "wide limits in #if"
#endif
_Static_assert(sizeof(int) == 4 && sizeof(long) == 8 && sizeof(long long) == 8, "LP64 widths");
int main(void) { return !(-INT_MAX - 1 == INT_MIN && -LONG_MAX - 1 == LONG_MIN && -LLONG_MAX - 1 == LLONG_MIN); }
#elif BUSTER_CASE == 3
#include <limits.h>
#define TYPE_IS(t, e) _Generic((e), t: 1, default: 0)
_Static_assert(TYPE_IS(int, SCHAR_MIN) && TYPE_IS(int, SCHAR_MAX) && TYPE_IS(int, UCHAR_MAX), "promoted char limits");
_Static_assert(TYPE_IS(int, CHAR_MIN) && TYPE_IS(int, CHAR_MAX), "promoted char value limits");
_Static_assert(TYPE_IS(int, SHRT_MIN) && TYPE_IS(int, SHRT_MAX) && TYPE_IS(int, USHRT_MAX), "promoted short limits");
int main(void) { return 0; }
#elif BUSTER_CASE == 4
#include <limits.h>
#define TYPE_IS(t, e) _Generic((e), t: 1, default: 0)
_Static_assert(TYPE_IS(int, INT_MIN) && TYPE_IS(int, INT_MAX) && TYPE_IS(unsigned int, UINT_MAX), "int limits");
_Static_assert(TYPE_IS(long, LONG_MIN) && TYPE_IS(long, LONG_MAX) && TYPE_IS(unsigned long, ULONG_MAX), "long limits");
_Static_assert(TYPE_IS(long long, LLONG_MIN) && TYPE_IS(long long, LLONG_MAX) && TYPE_IS(unsigned long long, ULLONG_MAX), "llong limits");
int main(void) { return 0; }
#elif BUSTER_CASE == 5
#include <stddef.h>
struct Pair { char head; long long value; short tail[3]; };
_Static_assert(offsetof(struct Pair, head) == 0 && offsetof(struct Pair, value) == 8, "LP64 head/value offsets");
_Static_assert(offsetof(struct Pair, tail) == 16, "LP64 tail offset");
_Static_assert(_Generic(offsetof(struct Pair, value), size_t: 1, default: 0), "offsetof type");
int main(void) { struct Pair p; return sizeof(p) < offsetof(struct Pair, tail) + sizeof(p.tail); }
#elif BUSTER_CASE == 6
#include <stddef.h>
_Static_assert(_Alignof(max_align_t) >= _Alignof(long double) && _Alignof(max_align_t) >= _Alignof(long long), "max_align_t scalar alignment");
_Static_assert(_Alignof(max_align_t) >= _Alignof(double) && _Alignof(max_align_t) >= _Alignof(void *), "max_align_t pointer alignment");
int main(void) { return _Alignof(max_align_t) < _Alignof(long double) || _Alignof(max_align_t) < _Alignof(void *); }
#elif BUSTER_CASE == 7
#include <stddef.h>
_Static_assert(_Generic(sizeof(char), size_t: 1, default: 0), "sizeof yields size_t");
_Static_assert(sizeof(size_t) == 8 && sizeof(ptrdiff_t) == 8, "LP64 stddef widths");
int main(void) {
    int a[2], *p = NULL;
    void *q = NULL;
    ptrdiff_t d = &a[1] - &a[0];
    return !(p == 0 && q == NULL && d == 1 && _Generic(&a[1] - &a[0], ptrdiff_t: 1, default: 0));
}
#elif BUSTER_CASE == 8
#include <stddef.h>
_Static_assert(sizeof(wchar_t) == 4 && (wchar_t)-1 < 0, "LP64 signed wchar_t");
_Static_assert(_Generic(L'x', wchar_t: 1, default: 0), "wide character constant type");
_Static_assert(sizeof(L"A") == 2 * sizeof(wchar_t), "wide string size");
int main(void) {
    wchar_t w = L"AB"[1];
    return !(w == L'B' && L"AB"[0] == L'A');
}
#elif BUSTER_CASE == 9
#include <stdint.h>
_Static_assert(sizeof(int_least8_t) == 1 && sizeof(int_least16_t) == 2, "least 8/16 widths");
_Static_assert(sizeof(int_least32_t) == 4 && sizeof(int_least64_t) == 8, "least 32/64 widths");
_Static_assert(INT_LEAST8_MIN == -128 && INT_LEAST8_MAX == 127 && UINT_LEAST8_MAX == 255, "least8 limits");
_Static_assert(INT_LEAST16_MIN == -32768 && INT_LEAST16_MAX == 32767 && UINT_LEAST16_MAX == 65535, "least16 limits");
_Static_assert(INT_LEAST32_MIN == -2147483647 - 1 && INT_LEAST32_MAX == 2147483647 && UINT_LEAST32_MAX == 4294967295U, "least32 limits");
_Static_assert(INT_LEAST64_MIN == -9223372036854775807L - 1 && INT_LEAST64_MAX == 9223372036854775807L && UINT_LEAST64_MAX == 18446744073709551615UL, "least64 limits");
int main(void) { return 0; }
#elif BUSTER_CASE == 10
#include <stdint.h>
#define TYPE_IS(t, e) _Generic((e), t: 1, default: 0)
#if INT_LEAST8_MIN != -128 || UINT_LEAST8_MAX != 255 || INT_LEAST16_MIN != -32768 || UINT_LEAST16_MAX != 65535 \
    || INT_LEAST32_MIN != -2147483647 - 1 || UINT_LEAST32_MAX != 4294967295U \
    || INT_LEAST64_MIN != -9223372036854775807L - 1 || UINT_LEAST64_MAX != 18446744073709551615UL
#error "least limits in #if"
#endif
_Static_assert(TYPE_IS(int, INT_LEAST8_MIN) && TYPE_IS(int, INT_LEAST8_MAX) && TYPE_IS(int, UINT_LEAST8_MAX) && TYPE_IS(int, INT_LEAST16_MIN) && TYPE_IS(int, INT_LEAST16_MAX) && TYPE_IS(int, UINT_LEAST16_MAX), "least 8/16 promoted");
_Static_assert(TYPE_IS(int, INT_LEAST32_MIN) && TYPE_IS(int, INT_LEAST32_MAX) && TYPE_IS(unsigned int, UINT_LEAST32_MAX), "least32 promoted");
_Static_assert(TYPE_IS(long, INT_LEAST64_MIN) && TYPE_IS(long, INT_LEAST64_MAX) && TYPE_IS(unsigned long, UINT_LEAST64_MAX), "least64 promoted");
int main(void) { return 0; }
#elif BUSTER_CASE == 11
#include <stdint.h>
_Static_assert(sizeof(int_fast8_t) == 1 && sizeof(int_fast64_t) == 8, "fast 8/64 widths");
_Static_assert(sizeof(int_fast16_t) == 8 && sizeof(int_fast32_t) == 8, "LP64 fast 16/32 widths");
_Static_assert(INT_FAST8_MIN == -128 && INT_FAST8_MAX == 127 && UINT_FAST8_MAX == 255, "fast8 limits");
_Static_assert(INT_FAST16_MIN == -9223372036854775807L - 1 && INT_FAST16_MAX == 9223372036854775807L && UINT_FAST16_MAX == 18446744073709551615UL, "fast16 limits");
_Static_assert(INT_FAST32_MIN == -9223372036854775807L - 1 && INT_FAST32_MAX == 9223372036854775807L && UINT_FAST32_MAX == 18446744073709551615UL, "fast32 limits");
_Static_assert(INT_FAST64_MIN == -9223372036854775807L - 1 && INT_FAST64_MAX == 9223372036854775807L && UINT_FAST64_MAX == 18446744073709551615UL, "fast64 limits");
int main(void) { return 0; }
#elif BUSTER_CASE == 12
#include <stdint.h>
#define TYPE_IS(t, e) _Generic((e), t: 1, default: 0)
#if INT_FAST8_MAX != 127 || INT_FAST16_MAX != 9223372036854775807L || INT_FAST32_MIN != -9223372036854775807L - 1 \
    || INT_FAST64_MAX != 9223372036854775807L || UINT_FAST32_MAX != 18446744073709551615UL
#error "fast limits in #if"
#endif
_Static_assert(TYPE_IS(int, INT_FAST8_MIN) && TYPE_IS(int, INT_FAST8_MAX) && TYPE_IS(int, UINT_FAST8_MAX), "fast8 promoted");
_Static_assert(TYPE_IS(long, INT_FAST16_MIN) && TYPE_IS(long, INT_FAST16_MAX) && TYPE_IS(unsigned long, UINT_FAST16_MAX) && TYPE_IS(long, INT_FAST32_MIN) && TYPE_IS(long, INT_FAST32_MAX) && TYPE_IS(unsigned long, UINT_FAST32_MAX), "fast16/32 promoted");
_Static_assert(TYPE_IS(long, INT_FAST64_MIN) && TYPE_IS(long, INT_FAST64_MAX) && TYPE_IS(unsigned long, UINT_FAST64_MAX), "fast64 promoted");
int main(void) { return 0; }
#elif BUSTER_CASE == 13
#include <stdint.h>
#define TYPE_IS(t, e) _Generic((e), t: 1, default: 0)
_Static_assert(sizeof(intptr_t) == 8 && sizeof(uintptr_t) == 8 && sizeof(void *) == 8, "LP64 pointers");
_Static_assert(TYPE_IS(long, (intptr_t)0) && TYPE_IS(unsigned long, (uintptr_t)0), "LP64 pointer types");
_Static_assert(INTPTR_MIN == -9223372036854775807L - 1 && INTPTR_MAX == 9223372036854775807L && UINTPTR_MAX == 18446744073709551615UL, "pointer limits");
_Static_assert(TYPE_IS(long, INTPTR_MIN) && TYPE_IS(long, INTPTR_MAX) && TYPE_IS(unsigned long, UINTPTR_MAX), "pointer limit types");
int main(void) {
    int x = 7; void *v = &x; intptr_t si = (intptr_t)v; uintptr_t ui = (uintptr_t)v;
    return !((void *)si == v && (void *)ui == v && *(int *)(void *)ui == 7);
}
#elif BUSTER_CASE == 14
#include <stdint.h>
#define TYPE_IS(t, e) _Generic((e), t: 1, default: 0)
_Static_assert(sizeof(intmax_t) == 8 && sizeof(uintmax_t) == 8, "LP64 intmax widths");
_Static_assert(TYPE_IS(long, (intmax_t)0) && TYPE_IS(unsigned long, (uintmax_t)0), "LP64 intmax types");
_Static_assert(INTMAX_MIN == -9223372036854775807L - 1 && INTMAX_MAX == 9223372036854775807L, "intmax limits");
_Static_assert(UINTMAX_MAX == 18446744073709551615UL && TYPE_IS(long, INTMAX_MIN) && TYPE_IS(long, INTMAX_MAX) && TYPE_IS(unsigned long, UINTMAX_MAX), "uintmax limits/types");
int main(void) { return 0; }
#elif BUSTER_CASE == 15
#include <stdint.h>
#define TYPE_IS(t, e) _Generic((e), t: 1, default: 0)
#if INT64_C(9223372036854775807) != INT_LEAST64_MAX || UINTMAX_C(18446744073709551615) != UINTMAX_MAX
#error "integer constant macros in #if"
#endif
_Static_assert(INT64_C(9223372036854775807) == INT_LEAST64_MAX && -INT64_C(9223372036854775807) - 1 == INT_LEAST64_MIN, "INT64_C value");
_Static_assert(UINTMAX_C(18446744073709551615) == UINTMAX_MAX, "UINTMAX_C value");
_Static_assert(TYPE_IS(int_least64_t, INT64_C(9223372036854775807)) && TYPE_IS(uintmax_t, UINTMAX_C(18446744073709551615)), "constant macros types");
int main(void) { return 0; }
#elif BUSTER_CASE == 16
#include <stddef.h>
#include <stdint.h>
#if PTRDIFF_MIN != -9223372036854775807L - 1 || PTRDIFF_MAX != 9223372036854775807L || SIZE_MAX != 18446744073709551615UL
#error "pointer limits in #if"
#endif
_Static_assert(_Generic((size_t)0, unsigned long: 1, default: 0) && _Generic((ptrdiff_t)0, long: 1, default: 0), "LP64 stddef types");
_Static_assert(_Generic(PTRDIFF_MIN, long: 1, default: 0) && _Generic(PTRDIFF_MAX, long: 1, default: 0) && _Generic(SIZE_MAX, unsigned long: 1, default: 0), "promoted pointer limit types");
_Static_assert(SIZE_MAX == (size_t)-1 && PTRDIFF_MIN == -PTRDIFF_MAX - 1, "limit relations");
int main(void) { int a[2]; return !(&a[1] - &a[0] == 1 && (size_t)sizeof(a) == 2 * sizeof(int)); }
#else
#error "BUSTER_CASE must be 1..16"
#endif
