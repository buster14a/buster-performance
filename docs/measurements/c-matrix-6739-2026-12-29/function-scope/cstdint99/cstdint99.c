// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// ISO C99 <stdint.h> integer constant macro checks for Linux x86-64 LP64.
// Compile with -DBUSTER_CASE=1..16; main returns 0 only when its checks hold.
#include <stdint.h>

#if BUSTER_CASE == 1
#if INT8_C(127) == INT8_MAX && INT8_C(0x7f) == INT8_MAX && INT8_C(0177) == INT8_MAX && INT8_C(42) == 42 && INT8_C(0x2a) == 42 && INT8_C(052) == 42
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && INT8_C(127) == INT8_MAX && INT8_C(0x7f) == INT8_MAX && INT8_C(0177) == INT8_MAX && INT8_C(42) == 42 && INT8_C(0x2a) == 42 && INT8_C(052) == 42 && sizeof(INT8_C(0)) == sizeof(int) && INT8_C(0) - 1 < 0);
}
#elif BUSTER_CASE == 2
#if INT16_C(32767) == INT16_MAX && INT16_C(0x7fff) == INT16_MAX && INT16_C(077777) == INT16_MAX && INT16_C(42) == 42 && INT16_C(0x2a) == 42 && INT16_C(052) == 42
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && INT16_C(32767) == INT16_MAX && INT16_C(0x7fff) == INT16_MAX && INT16_C(077777) == INT16_MAX && INT16_C(42) == 42 && INT16_C(0x2a) == 42 && INT16_C(052) == 42 && sizeof(INT16_C(0)) == sizeof(int) && INT16_C(0) - 1 < 0);
}
#elif BUSTER_CASE == 3
#if INT32_C(2147483647) == INT32_MAX && INT32_C(0x7fffffff) == INT32_MAX && INT32_C(017777777777) == INT32_MAX && INT32_C(42) == 42 && INT32_C(0x2a) == 42 && INT32_C(052) == 42
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && INT32_C(2147483647) == INT32_MAX && INT32_C(0x7fffffff) == INT32_MAX && INT32_C(017777777777) == INT32_MAX && INT32_C(42) == 42 && INT32_C(0x2a) == 42 && INT32_C(052) == 42 && sizeof(INT32_C(0)) == sizeof(int) && INT32_C(0) - 1 < 0);
}
#elif BUSTER_CASE == 4
#if INT64_C(9223372036854775807) == INT64_MAX && INT64_C(0x7fffffffffffffff) == INT64_MAX && INT64_C(0777777777777777777777) == INT64_MAX && INT64_C(42) == 42 && INT64_C(0x2a) == 42 && INT64_C(052) == 42
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && INT64_C(9223372036854775807) == INT64_MAX && INT64_C(0x7fffffffffffffff) == INT64_MAX && INT64_C(0777777777777777777777) == INT64_MAX && INT64_C(42) == 42 && INT64_C(0x2a) == 42 && INT64_C(052) == 42 && sizeof(INT64_C(0)) == sizeof(long) && INT64_C(0) - 1 < 0);
}
#elif BUSTER_CASE == 5
#if INTMAX_C(9223372036854775807) == INTMAX_MAX && INTMAX_C(0x7fffffffffffffff) == INTMAX_MAX && INTMAX_C(0777777777777777777777) == INTMAX_MAX && INTMAX_C(42) == 42 && INTMAX_C(0x2a) == 42 && INTMAX_C(052) == 42
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && INTMAX_C(9223372036854775807) == INTMAX_MAX && INTMAX_C(0x7fffffffffffffff) == INTMAX_MAX && INTMAX_C(0777777777777777777777) == INTMAX_MAX && INTMAX_C(42) == 42 && INTMAX_C(0x2a) == 42 && INTMAX_C(052) == 42 && sizeof(INTMAX_C(0)) == sizeof(long) && INTMAX_C(0) - 1 < 0);
}
#elif BUSTER_CASE == 6
#if UINT8_C(255) == UINT8_MAX && UINT8_C(0xff) == UINT8_MAX && UINT8_C(0377) == UINT8_MAX && UINT8_C(42) == 42 && UINT8_C(0x2a) == 42 && UINT8_C(052) == 42
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && UINT8_C(255) == UINT8_MAX && UINT8_C(0xff) == UINT8_MAX && UINT8_C(0377) == UINT8_MAX && UINT8_C(42) == 42 && UINT8_C(0x2a) == 42 && UINT8_C(052) == 42 && sizeof(UINT8_C(0)) == sizeof(int) && UINT8_C(0) - 1 < 0);
}
#elif BUSTER_CASE == 7
#if UINT16_C(65535) == UINT16_MAX && UINT16_C(0xffff) == UINT16_MAX && UINT16_C(0177777) == UINT16_MAX && UINT16_C(42) == 42 && UINT16_C(0x2a) == 42 && UINT16_C(052) == 42
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && UINT16_C(65535) == UINT16_MAX && UINT16_C(0xffff) == UINT16_MAX && UINT16_C(0177777) == UINT16_MAX && UINT16_C(42) == 42 && UINT16_C(0x2a) == 42 && UINT16_C(052) == 42 && sizeof(UINT16_C(0)) == sizeof(int) && UINT16_C(0) - 1 < 0);
}
#elif BUSTER_CASE == 8
#if UINT32_C(4294967295) == UINT32_MAX && UINT32_C(0xffffffff) == UINT32_MAX && UINT32_C(037777777777) == UINT32_MAX && UINT32_C(42) == 42 && UINT32_C(0x2a) == 42 && UINT32_C(052) == 42
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && UINT32_C(4294967295) == UINT32_MAX && UINT32_C(0xffffffff) == UINT32_MAX && UINT32_C(037777777777) == UINT32_MAX && UINT32_C(42) == 42 && UINT32_C(0x2a) == 42 && UINT32_C(052) == 42 && sizeof(UINT32_C(0)) == sizeof(unsigned int) && UINT32_C(0) - 1 > 0);
}
#elif BUSTER_CASE == 9
#if UINT64_C(18446744073709551615) == UINT64_MAX && UINT64_C(0xffffffffffffffff) == UINT64_MAX && UINT64_C(01777777777777777777777) == UINT64_MAX && UINT64_C(42) == 42 && UINT64_C(0x2a) == 42 && UINT64_C(052) == 42
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && UINT64_C(18446744073709551615) == UINT64_MAX && UINT64_C(0xffffffffffffffff) == UINT64_MAX && UINT64_C(01777777777777777777777) == UINT64_MAX && UINT64_C(42) == 42 && UINT64_C(0x2a) == 42 && UINT64_C(052) == 42 && sizeof(UINT64_C(0)) == sizeof(unsigned long) && UINT64_C(0) - 1 > 0);
}
#elif BUSTER_CASE == 10
#if UINTMAX_C(18446744073709551615) == UINTMAX_MAX && UINTMAX_C(0xffffffffffffffff) == UINTMAX_MAX && UINTMAX_C(01777777777777777777777) == UINTMAX_MAX && UINTMAX_C(42) == 42 && UINTMAX_C(0x2a) == 42 && UINTMAX_C(052) == 42
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && UINTMAX_C(18446744073709551615) == UINTMAX_MAX && UINTMAX_C(0xffffffffffffffff) == UINTMAX_MAX && UINTMAX_C(01777777777777777777777) == UINTMAX_MAX && UINTMAX_C(42) == 42 && UINTMAX_C(0x2a) == 42 && UINTMAX_C(052) == 42 && sizeof(UINTMAX_C(0)) == sizeof(unsigned long) && UINTMAX_C(0) - 1 > 0);
}
#elif BUSTER_CASE == 11
#if INT8_C(127) == INT8_MAX && INT16_C(32767) == INT16_MAX && UINT8_C(255) == UINT8_MAX && UINT16_C(65535) == UINT16_MAX
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && sizeof(INT8_C(0)) == sizeof(int) && sizeof(INT16_C(0)) == sizeof(int) && sizeof(UINT8_C(0)) == sizeof(int) && sizeof(UINT16_C(0)) == sizeof(int) && INT8_C(0) - 1 < 0 && INT16_C(0) - 1 < 0 && UINT8_C(0) - 1 < 0 && UINT16_C(0) - 1 < 0);
}
#elif BUSTER_CASE == 12
#if INT32_C(2147483647) == INT32_MAX && UINT32_C(4294967295) == UINT32_MAX
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && sizeof(INT32_C(0)) == sizeof(int) && INT32_C(0) - 1 < 0 && sizeof(UINT32_C(0)) == sizeof(unsigned int) && UINT32_C(0) - 1 > 0);
}
#elif BUSTER_CASE == 13
#if INT64_C(9223372036854775807) == INT64_MAX && INTMAX_C(9223372036854775807) == INTMAX_MAX && UINT64_C(18446744073709551615) == UINT64_MAX && UINTMAX_C(18446744073709551615) == UINTMAX_MAX
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && sizeof(INT64_C(0)) == sizeof(long) && sizeof(INTMAX_C(0)) == sizeof(long) && sizeof(UINT64_C(0)) == sizeof(unsigned long) && sizeof(UINTMAX_C(0)) == sizeof(unsigned long) && INT64_C(0) - 1 < 0 && INTMAX_C(0) - 1 < 0 && UINT64_C(0) - 1 > 0 && UINTMAX_C(0) - 1 > 0);
}
#elif BUSTER_CASE == 14
static const int_least8_t buster_i8 = INT8_C(0x7f);
static const int_least16_t buster_i16 = INT16_C(077777);
static const int_least32_t buster_i32 = INT32_C(2147483647);
static const int_least64_t buster_i64 = INT64_C(0x7fffffffffffffff);
static const intmax_t buster_imax = INTMAX_C(0777777777777777777777);
int main(void)
{
    return !(buster_i8 == INT8_MAX && buster_i16 == INT16_MAX && buster_i32 == INT32_MAX && buster_i64 == INT64_MAX && buster_imax == INTMAX_MAX && sizeof(int_least8_t) == 1 && sizeof(int_least16_t) == 2 && sizeof(int_least32_t) == 4 && sizeof(int_least64_t) == 8 && sizeof(intmax_t) == 8);
}
#elif BUSTER_CASE == 15
static const uint_least8_t buster_u8 = UINT8_C(0377);
static const uint_least16_t buster_u16 = UINT16_C(0xffff);
static const uint_least32_t buster_u32 = UINT32_C(4294967295);
static const uint_least64_t buster_u64 = UINT64_C(01777777777777777777777);
static const uintmax_t buster_umax = UINTMAX_C(0xffffffffffffffff);
int main(void)
{
    return !(buster_u8 == UINT8_MAX && buster_u16 == UINT16_MAX && buster_u32 == UINT32_MAX && buster_u64 == UINT64_MAX && buster_umax == UINTMAX_MAX && sizeof(uint_least8_t) == 1 && sizeof(uint_least16_t) == 2 && sizeof(uint_least32_t) == 4 && sizeof(uint_least64_t) == 8 && sizeof(uintmax_t) == 8);
}
#elif BUSTER_CASE == 16
#if INT8_C(127) == INT8_MAX && INT16_C(32767) == INT16_MAX && INT32_C(2147483647) == INT32_MAX && INT64_C(9223372036854775807) == INT64_MAX && INTMAX_C(9223372036854775807) == INTMAX_MAX && UINT8_C(255) == UINT8_MAX && UINT16_C(65535) == UINT16_MAX && UINT32_C(4294967295) == UINT32_MAX && UINT64_C(18446744073709551615) == UINT64_MAX && UINTMAX_C(18446744073709551615) == UINTMAX_MAX
#define BUSTER_CASE_OK 1
#else
#define BUSTER_CASE_OK 0
#endif
int main(void)
{
    return !(BUSTER_CASE_OK && sizeof(char[INT8_C(42)]) == 42 && sizeof(char[UINT16_C(0x2a)]) == 42 && sizeof(char[INT32_C(052)]) == 42 && sizeof(char[UINT64_C(42)]) == 42 && sizeof(char[INTMAX_C(0x2a)]) == 42 && sizeof(char[UINTMAX_C(052)]) == 42);
}
#else
#error "BUSTER_CASE must be defined as one of 1..16"
#endif
