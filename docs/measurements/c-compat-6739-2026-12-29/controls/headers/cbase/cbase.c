// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Positive C17 conformance fixture for freestanding <stddef.h> and <stdint.h>
// on Linux x86-64 LP64. Compile one selector with -DBUSTER_CASE=1..16; each
// main returns zero on success or a positive error code.
#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to a value from 1 to 16"
#elif BUSTER_CASE < 1 || BUSTER_CASE > 16
#error "BUSTER_CASE must be from 1 to 16"
#elif BUSTER_CASE == 1
#include <stddef.h>

int main(void)
{
    int result = 0;
    // C17 7.19p2: size_t is an unsigned integer type; Linux LP64 uses unsigned long, 8 bytes.
    if (sizeof(size_t) != 8) {
        result = 1;
    }
    if (_Alignof(size_t) != 8) {
        result = 2;
    }
    if (_Generic((size_t)0, unsigned long: 1, default: 0) != 1) {
        result = 3;
    }
    if (!((size_t)0 - (size_t)1 > (size_t)0)) {
        result = 4;
    }
    // C17 6.5.3.4p5: sizeof yields a value whose type is size_t.
    if (_Generic(sizeof(size_t), size_t: 1, default: 0) != 1) {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 2
#include <stddef.h>

int main(void)
{
    int result = 0;
    int values[8];
    const ptrdiff_t difference = &values[6] - &values[1];
    // C17 7.19p2: ptrdiff_t is the signed pointer-difference type; LP64 uses long, 8 bytes.
    if (sizeof(ptrdiff_t) != 8) {
        result = 1;
    }
    if (_Alignof(ptrdiff_t) != 8) {
        result = 2;
    }
    if (_Generic((ptrdiff_t)0, long: 1, default: 0) != 1) {
        result = 3;
    }
    if (!((ptrdiff_t)-1 < 0)) {
        result = 4;
    }
    // C17 7.19p2: subtracting these elements yields 5 with type ptrdiff_t.
    if (difference != 5 || _Generic(&values[6] - &values[1], ptrdiff_t: 1, default: 0) != 1) {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 3
#include <stddef.h>

int main(void)
{
    int result = 0;
    const wchar_t letter = L'A';
    // C17 7.19p2: wchar_t is an integer type; Linux LP64 uses signed int, 4 bytes.
    if (sizeof(wchar_t) != 4) {
        result = 1;
    }
    if (_Alignof(wchar_t) != 4) {
        result = 2;
    }
    if (_Generic((wchar_t)0, int: 1, default: 0) != 1) {
        result = 3;
    }
    if (!((wchar_t)-1 < 0)) {
        result = 4;
    }
    // C17 6.4.4.4: a wide character constant has type wchar_t.
    if (letter != 65 || _Generic(L'A', wchar_t: 1, default: 0) != 1) {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 4
#include <stddef.h>

struct MaxAlignProbe
{
    char tag;
    max_align_t aligned;
};

int main(void)
{
    int result = 0;
    const size_t required = _Alignof(max_align_t);
    // C17 7.19p2: max_align_t aligns at least as strictly as every scalar type; LP64 uses 16,
    // and Clang/GCC define it as a 32-byte struct holding long long and long double.
    if (sizeof(max_align_t) != 32 || required != 16) {
        result = 1;
    }
    if (required < _Alignof(char) || required < _Alignof(short) || required < _Alignof(int) ||
        required < _Alignof(long) || required < _Alignof(long long) || required < _Alignof(float) ||
        required < _Alignof(double) || required < _Alignof(long double) || required < _Alignof(void*) ||
        required < _Alignof(void (*)(void))) {
        result = 2;
    }
    // Linux LP64 layout: the aligned member starts at 16 and the probe is 48 bytes.
    if (_Alignof(struct MaxAlignProbe) != 16 || sizeof(struct MaxAlignProbe) != 48) {
        result = 3;
    }
    return result;
}
#elif BUSTER_CASE == 5
#include <stddef.h>

struct OffsetInner
{
    short a;
    double b;
};

struct OffsetSample
{
    char tag;
    int value;
    char bytes[3];
    long wide;
    struct OffsetInner inner;
    char tail;
};

enum
{
    offset_value = offsetof(struct OffsetSample, value),
    offset_tail = offsetof(struct OffsetSample, tail)
};

int main(void)
{
    int result = 0;
    // C17 7.19p3: offsetof is an integer constant expression with type size_t.
    if (sizeof(offsetof(struct OffsetSample, wide)) != sizeof(size_t)) {
        result = 1;
    }
    if (_Generic(offsetof(struct OffsetSample, wide), size_t: 1, default: 0) != 1) {
        result = 2;
    }
    // Linux LP64 layout: tag 0, value 4, bytes 8, wide 16, inner 24, tail 40, size 48.
    if (offsetof(struct OffsetSample, tag) != 0 || offsetof(struct OffsetSample, value) != 4) {
        result = 3;
    }
    if (offsetof(struct OffsetSample, bytes) != 8 || offsetof(struct OffsetSample, bytes[2]) != 10) {
        result = 4;
    }
    if (offsetof(struct OffsetSample, wide) != 16 || offsetof(struct OffsetSample, inner) != 24) {
        result = 5;
    }
    if (offsetof(struct OffsetSample, inner.a) != 24 || offsetof(struct OffsetSample, inner.b) != 32) {
        result = 6;
    }
    if (offsetof(struct OffsetSample, tail) != 40 || sizeof(struct OffsetSample) != 48) {
        result = 7;
    }
    if (offset_value != 4 || offset_tail != 40) {
        result = 8;
    }
    return result;
}
#elif BUSTER_CASE == 6
#include <stddef.h>

int main(void)
{
    int result = 0;
    int* int_pointer = NULL;
    double* double_pointer = NULL;
    void (*function_pointer)(void) = NULL;
    // C17 7.19p3: NULL expands to an implementation-defined null pointer constant;
    // Linux headers define it as ((void*)0), equal to 0 and usable for any pointer.
    if (int_pointer != 0) {
        result = 1;
    }
    if (double_pointer != (void*)0) {
        result = 2;
    }
    if (function_pointer != NULL) {
        result = 3;
    }
    if ((NULL == 0) != 1) {
        result = 4;
    }
    const int choose_null = 1;
    int* selected = choose_null ? NULL : &result;
    if (selected != 0) {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 7
#include <stdint.h>

int main(void)
{
    int result = 0;
    // C17 7.20.1.1, 7.20.2.1: exact 8-bit types; LP64 uses signed/unsigned char,
    // 1 byte, limits -128..127 and 0..255.
    if (sizeof(int8_t) != 1 || sizeof(uint8_t) != 1) {
        result = 1;
    }
    if (_Alignof(int8_t) != 1 || _Alignof(uint8_t) != 1) {
        result = 2;
    }
    if (_Generic((int8_t)0, signed char: 1, default: 0) != 1 ||
        _Generic((uint8_t)0, unsigned char: 1, default: 0) != 1) {
        result = 3;
    }
    if (INT8_MIN != -128 || INT8_MAX != 127 || UINT8_MAX != 255) {
        result = 4;
    }
    if ((int8_t)INT8_MIN != -128 || (uint8_t)UINT8_MAX != 255) {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 8
#include <stdint.h>

int main(void)
{
    int result = 0;
    // C17 7.20.1.1, 7.20.2.1: exact 16-bit types; LP64 uses short, 2 bytes,
    // limits -32768..32767 and 0..65535.
    if (sizeof(int16_t) != 2 || sizeof(uint16_t) != 2) {
        result = 1;
    }
    if (_Alignof(int16_t) != 2 || _Alignof(uint16_t) != 2) {
        result = 2;
    }
    if (_Generic((int16_t)0, short: 1, default: 0) != 1 ||
        _Generic((uint16_t)0, unsigned short: 1, default: 0) != 1) {
        result = 3;
    }
    if (INT16_MIN != (-32767 - 1) || INT16_MAX != 32767 || UINT16_MAX != 65535) {
        result = 4;
    }
    if ((int16_t)INT16_MIN != (-32767 - 1) || (uint16_t)UINT16_MAX != 65535) {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 9
#include <stdint.h>

int main(void)
{
    int result = 0;
    // C17 7.20.1.1, 7.20.2.1: exact 32-bit types; LP64 uses int, 4 bytes,
    // limits -2147483648..2147483647 and 0..4294967295.
    if (sizeof(int32_t) != 4 || sizeof(uint32_t) != 4) {
        result = 1;
    }
    if (_Alignof(int32_t) != 4 || _Alignof(uint32_t) != 4) {
        result = 2;
    }
    if (_Generic((int32_t)0, int: 1, default: 0) != 1 ||
        _Generic((uint32_t)0, unsigned int: 1, default: 0) != 1) {
        result = 3;
    }
    if (INT32_MIN != (-2147483647 - 1) || INT32_MAX != 2147483647 || UINT32_MAX != 4294967295U) {
        result = 4;
    }
    if ((int32_t)INT32_MIN != (-2147483647 - 1) || (uint32_t)UINT32_MAX != 4294967295U) {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 10
#include <stdint.h>

int main(void)
{
    int result = 0;
    // C17 7.20.1.1, 7.20.2.1: exact 64-bit types; LP64 uses long, 8 bytes,
    // limits LONG_MIN..LONG_MAX and 0..ULONG_MAX.
    if (sizeof(int64_t) != 8 || sizeof(uint64_t) != 8) {
        result = 1;
    }
    if (_Alignof(int64_t) != 8 || _Alignof(uint64_t) != 8) {
        result = 2;
    }
    if (_Generic((int64_t)0, long: 1, default: 0) != 1 ||
        _Generic((uint64_t)0, unsigned long: 1, default: 0) != 1) {
        result = 3;
    }
    if (INT64_MIN != (-9223372036854775807L - 1) || INT64_MAX != 9223372036854775807L ||
        UINT64_MAX != 18446744073709551615UL) {
        result = 4;
    }
    if ((int64_t)INT64_MIN != (-9223372036854775807L - 1) ||
        (uint64_t)UINT64_MAX != 18446744073709551615UL) {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 11
#include <stdint.h>

int main(void)
{
    int result = 0;
    // C17 7.20.1.2, 7.20.2.2: least 8-bit types; LP64 uses char, limits -128..127/255.
    if (sizeof(int_least8_t) != 1 || sizeof(uint_least8_t) != 1 ||
        _Alignof(int_least8_t) != 1 || _Alignof(uint_least8_t) != 1) {
        result = 1;
    }
    if (_Generic((int_least8_t)0, signed char: 1, default: 0) != 1 ||
        _Generic((uint_least8_t)0, unsigned char: 1, default: 0) != 1 ||
        INT_LEAST8_MIN != -128 || INT_LEAST8_MAX != 127 || UINT_LEAST8_MAX != 255) {
        result = 2;
    }
    // C17 7.20.1.2, 7.20.2.2: least 16-bit types; LP64 uses short, limits -32768..32767/65535.
    if (sizeof(int_least16_t) != 2 || sizeof(uint_least16_t) != 2 ||
        _Alignof(int_least16_t) != 2 || _Alignof(uint_least16_t) != 2) {
        result = 3;
    }
    if (_Generic((int_least16_t)0, short: 1, default: 0) != 1 ||
        _Generic((uint_least16_t)0, unsigned short: 1, default: 0) != 1 ||
        INT_LEAST16_MIN != (-32767 - 1) || INT_LEAST16_MAX != 32767 || UINT_LEAST16_MAX != 65535) {
        result = 4;
    }
    // C17 7.20.1.2, 7.20.2.2: least 32-bit types; LP64 uses int, limits -2147483648..2147483647.
    if (sizeof(int_least32_t) != 4 || sizeof(uint_least32_t) != 4 ||
        _Alignof(int_least32_t) != 4 || _Alignof(uint_least32_t) != 4) {
        result = 5;
    }
    if (_Generic((int_least32_t)0, int: 1, default: 0) != 1 ||
        _Generic((uint_least32_t)0, unsigned int: 1, default: 0) != 1 ||
        INT_LEAST32_MIN != (-2147483647 - 1) || INT_LEAST32_MAX != 2147483647 ||
        UINT_LEAST32_MAX != 4294967295U) {
        result = 6;
    }
    // C17 7.20.1.2, 7.20.2.2: least 64-bit types; LP64 uses long, limits LONG_MIN..LONG_MAX/ULONG_MAX.
    if (sizeof(int_least64_t) != 8 || sizeof(uint_least64_t) != 8 ||
        _Alignof(int_least64_t) != 8 || _Alignof(uint_least64_t) != 8) {
        result = 7;
    }
    if (_Generic((int_least64_t)0, long: 1, default: 0) != 1 ||
        _Generic((uint_least64_t)0, unsigned long: 1, default: 0) != 1 ||
        INT_LEAST64_MIN != (-9223372036854775807L - 1) ||
        INT_LEAST64_MAX != 9223372036854775807L ||
        UINT_LEAST64_MAX != 18446744073709551615UL) {
        result = 8;
    }
    return result;
}
#elif BUSTER_CASE == 12
#include <stdint.h>

int main(void)
{
    int result = 0;
    // C17 7.20.1.3, 7.20.2.3: fast 8-bit types; LP64 uses char, limits -128..127/255.
    if (sizeof(int_fast8_t) != 1 || sizeof(uint_fast8_t) != 1 ||
        _Alignof(int_fast8_t) != 1 || _Alignof(uint_fast8_t) != 1) {
        result = 1;
    }
    if (_Generic((int_fast8_t)0, signed char: 1, default: 0) != 1 ||
        _Generic((uint_fast8_t)0, unsigned char: 1, default: 0) != 1 ||
        INT_FAST8_MIN != -128 || INT_FAST8_MAX != 127 || UINT_FAST8_MAX != 255) {
        result = 2;
    }
    // C17 7.20.1.3: fast 16-bit is at least 2 bytes; LP64 headers use short (2) or long (8).
    if (sizeof(int_fast16_t) < 2 || sizeof(uint_fast16_t) != sizeof(int_fast16_t) ||
        !((int_fast16_t)-1 < 0) || !((uint_fast16_t)-1 > 0)) {
        result = 3;
    }
    if ((uintmax_t)INT_FAST16_MAX + 1u != (uintmax_t)1u << (sizeof(int_fast16_t) * 8u - 1u) ||
        INT_FAST16_MIN != -INT_FAST16_MAX - 1 ||
        (uintmax_t)UINT_FAST16_MAX != (uintmax_t)INT_FAST16_MAX * 2u + 1u) {
        result = 4;
    }
    // C17 7.20.1.3: fast 32-bit is at least 4 bytes; LP64 headers use int (4) or long (8).
    if (sizeof(int_fast32_t) < 4 || sizeof(uint_fast32_t) != sizeof(int_fast32_t) ||
        !((int_fast32_t)-1 < 0) || !((uint_fast32_t)-1 > 0)) {
        result = 5;
    }
    if ((uintmax_t)INT_FAST32_MAX + 1u != (uintmax_t)1u << (sizeof(int_fast32_t) * 8u - 1u) ||
        INT_FAST32_MIN != -INT_FAST32_MAX - 1 ||
        (uintmax_t)UINT_FAST32_MAX != (uintmax_t)INT_FAST32_MAX * 2u + 1u) {
        result = 6;
    }
    // C17 7.20.1.3, 7.20.2.3: fast 64-bit types; LP64 uses long, limits LONG_MIN..LONG_MAX/ULONG_MAX.
    if (sizeof(int_fast64_t) != 8 || sizeof(uint_fast64_t) != 8 ||
        _Alignof(int_fast64_t) != 8 || _Alignof(uint_fast64_t) != 8) {
        result = 7;
    }
    if (_Generic((int_fast64_t)0, long: 1, default: 0) != 1 ||
        _Generic((uint_fast64_t)0, unsigned long: 1, default: 0) != 1 ||
        INT_FAST64_MIN != (-9223372036854775807L - 1) ||
        INT_FAST64_MAX != 9223372036854775807L ||
        UINT_FAST64_MAX != 18446744073709551615UL) {
        result = 8;
    }
    return result;
}
#elif BUSTER_CASE == 13
#include <stdint.h>

int main(void)
{
    int result = 0;
    int object = 0;
    void* pointer = &object;
    // C17 7.20.1.4, 7.20.2.4: pointer-width types; LP64 uses long, 8 bytes,
    // limits LONG_MIN..LONG_MAX and 0..ULONG_MAX.
    if (sizeof(intptr_t) != 8 || sizeof(uintptr_t) != 8) {
        result = 1;
    }
    if (_Alignof(intptr_t) != 8 || _Alignof(uintptr_t) != 8) {
        result = 2;
    }
    if (_Generic((intptr_t)0, long: 1, default: 0) != 1 ||
        _Generic((uintptr_t)0, unsigned long: 1, default: 0) != 1) {
        result = 3;
    }
    if (!((intptr_t)-1 < 0) || !((uintptr_t)-1 > 0)) {
        result = 4;
    }
    if (INTPTR_MIN != (-9223372036854775807L - 1) || INTPTR_MAX != 9223372036854775807L ||
        UINTPTR_MAX != 18446744073709551615UL) {
        result = 5;
    }
    // C17 7.20.1.4: converting a pointer to an integer type and back preserves the pointer.
    if ((void*)(intptr_t)pointer != pointer) {
        result = 6;
    }
    if ((void*)(uintptr_t)pointer != pointer) {
        result = 7;
    }
    return result;
}
#elif BUSTER_CASE == 14
#include <stdint.h>

int main(void)
{
    int result = 0;
    // C17 7.20.1.5, 7.20.2.5: greatest-width types; LP64 uses long, 8 bytes,
    // limits LONG_MIN..LONG_MAX and 0..ULONG_MAX.
    if (sizeof(intmax_t) != 8 || sizeof(uintmax_t) != 8) {
        result = 1;
    }
    if (_Alignof(intmax_t) != 8 || _Alignof(uintmax_t) != 8) {
        result = 2;
    }
    if (_Generic((intmax_t)0, long: 1, default: 0) != 1 ||
        _Generic((uintmax_t)0, unsigned long: 1, default: 0) != 1) {
        result = 3;
    }
    if (INTMAX_MIN != (-9223372036854775807L - 1) || INTMAX_MAX != 9223372036854775807L ||
        UINTMAX_MAX != 18446744073709551615UL) {
        result = 4;
    }
    if (sizeof(intmax_t) < sizeof(long long) || sizeof(uintmax_t) < sizeof(unsigned long long)) {
        result = 5;
    }
    if ((intmax_t)INT64_MIN != INTMAX_MIN || (uintmax_t)UINT64_MAX != UINTMAX_MAX) {
        result = 6;
    }
    return result;
}
#elif BUSTER_CASE == 15
#include <stddef.h>
#include <stdint.h>

int main(void)
{
    int result = 0;
    // C17 7.20.3: PTRDIFF_MIN/MAX bound ptrdiff_t; LP64 long gives -2^63..2^63-1.
    if (PTRDIFF_MIN != (ptrdiff_t)(-9223372036854775807L - 1) ||
        PTRDIFF_MAX != (ptrdiff_t)9223372036854775807L) {
        result = 1;
    }
    // C17 7.20.3: SIZE_MAX is the maximum size_t value; LP64 unsigned long gives ULONG_MAX.
    if (SIZE_MAX != 18446744073709551615UL || SIZE_MAX != (size_t)-1) {
        result = 2;
    }
    // C17 7.20.3: SIG_ATOMIC_MIN/MAX bound sig_atomic_t; Linux LP64 int gives INT_MIN..INT_MAX.
    if (SIG_ATOMIC_MIN != (-2147483647 - 1) || SIG_ATOMIC_MAX != 2147483647) {
        result = 3;
    }
    // C17 7.20.3: WCHAR_MIN/MAX bound wchar_t; LP64 signed int gives INT_MIN..INT_MAX.
    if (WCHAR_MIN != (wchar_t)(-2147483647 - 1) || WCHAR_MAX != (wchar_t)2147483647) {
        result = 4;
    }
    // C17 7.20.3: WINT_MIN/MAX bound wint_t; Linux LP64 unsigned int gives 0..UINT_MAX.
    if (WINT_MIN != 0u || WINT_MAX != 4294967295u) {
        result = 5;
    }
    if (!((ptrdiff_t)-1 < 0) || !((wchar_t)-1 < 0) || !((size_t)-1 > 0)) {
        result = 6;
    }
    return result;
}
#elif BUSTER_CASE == 16
#include <stdint.h>

static const int_least8_t cbase_i8_max = INT8_C(127);
static const int_least16_t cbase_i16_max = INT16_C(32767);
static const int_least32_t cbase_i32_max = INT32_C(2147483647);
static const int_least64_t cbase_i64_max = INT64_C(9223372036854775807);
static const intmax_t cbase_imax_max = INTMAX_C(9223372036854775807);
static const uint_least8_t cbase_u8_max = UINT8_C(255);
static const uint_least16_t cbase_u16_max = UINT16_C(65535);
static const uint_least32_t cbase_u32_max = UINT32_C(4294967295);
static const uint_least64_t cbase_u64_max = UINT64_C(18446744073709551615);
static const uintmax_t cbase_umax_max = UINTMAX_C(18446744073709551615);

int main(void)
{
    int result = 0;
    // C17 7.20.4: INTN_C values initialize int_leastN_t; signed 8-bit range is -128..127.
    if (cbase_i8_max != INT_LEAST8_MAX || -INT8_C(127) - 1 != INT_LEAST8_MIN) {
        result = 1;
    }
    // C17 7.20.4: INT16_C value initializes int_least16_t; signed 16-bit range is -32768..32767.
    if (cbase_i16_max != INT_LEAST16_MAX || -INT16_C(32767) - 1 != INT_LEAST16_MIN) {
        result = 2;
    }
    // C17 7.20.4: INT32_C value initializes int_least32_t; signed 32-bit range is INT_MIN..INT_MAX.
    if (cbase_i32_max != INT_LEAST32_MAX || -INT32_C(2147483647) - 1 != INT_LEAST32_MIN) {
        result = 3;
    }
    // C17 7.20.4: INT64_C value initializes int_least64_t; signed 64-bit range is LONG_MIN..LONG_MAX.
    if (cbase_i64_max != INT_LEAST64_MAX || -INT64_C(9223372036854775807) - 1 != INT_LEAST64_MIN) {
        result = 4;
    }
    // C17 7.20.4: INTMAX_C value initializes intmax_t; LP64 range is LONG_MIN..LONG_MAX.
    if (cbase_imax_max != INTMAX_MAX || -INTMAX_C(9223372036854775807) - 1 != INTMAX_MIN) {
        result = 5;
    }
    // C17 7.20.4: UINT8_C value initializes uint_least8_t; unsigned 8-bit max is 255.
    if (cbase_u8_max != UINT_LEAST8_MAX) {
        result = 6;
    }
    // C17 7.20.4: UINT16_C value initializes uint_least16_t; unsigned 16-bit max is 65535.
    if (cbase_u16_max != UINT_LEAST16_MAX) {
        result = 7;
    }
    // C17 7.20.4: UINT32_C value initializes uint_least32_t; unsigned 32-bit max is 4294967295.
    if (cbase_u32_max != UINT_LEAST32_MAX) {
        result = 8;
    }
    // C17 7.20.4: UINT64_C value initializes uint_least64_t; LP64 unsigned max is ULONG_MAX.
    if (cbase_u64_max != UINT_LEAST64_MAX) {
        result = 9;
    }
    // C17 7.20.4: UINTMAX_C value initializes uintmax_t; LP64 unsigned max is ULONG_MAX.
    if (cbase_umax_max != UINTMAX_MAX) {
        result = 10;
    }
    return result;
}
#endif
