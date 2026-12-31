// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if BUSTER_CASE == 1
int main(void)
{
    _Static_assert(sizeof(int8_t) == 1 && sizeof(int16_t) == 2, "exact signed widths");
    _Static_assert(sizeof(int32_t) == 4 && sizeof(int64_t) == 8, "exact signed widths");
    _Static_assert(INT8_MIN == -128 && INT8_MAX == 127, "int8 limits");
    _Static_assert(INT16_MIN == -32768 && INT16_MAX == 32767, "int16 limits");
    _Static_assert(INT32_MIN == (-2147483647 - 1) && INT32_MAX == 2147483647, "int32 limits");
    _Static_assert(INT64_MIN == (-9223372036854775807LL - 1) && INT64_MAX == 9223372036854775807LL, "int64 limits");
    return (INT8_MIN < 0 && INT16_MIN < 0 && INT32_MIN < 0 && INT64_MIN < 0) ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    _Static_assert(sizeof(uint8_t) == 1 && sizeof(uint16_t) == 2, "exact unsigned widths");
    _Static_assert(sizeof(uint32_t) == 4 && sizeof(uint64_t) == 8, "exact unsigned widths");
    _Static_assert((uintmax_t)UINT8_MAX == (uintmax_t)255 && (uintmax_t)UINT16_MAX == (uintmax_t)65535, "uint8/16 limits");
    _Static_assert((uintmax_t)UINT32_MAX == (uintmax_t)4294967295U, "uint32 limit");
    _Static_assert((uintmax_t)UINT64_MAX == (uintmax_t)18446744073709551615ULL, "uint64 limit");
    return ((uintmax_t)UINT8_MAX == (uintmax_t)255 && (uintmax_t)UINT16_MAX == (uintmax_t)65535 && (uintmax_t)UINT32_MAX == (uintmax_t)4294967295U && (uintmax_t)UINT64_MAX == (uintmax_t)18446744073709551615ULL) ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    _Static_assert(sizeof(int_least8_t) >= sizeof(int8_t) && sizeof(int_least16_t) >= sizeof(int16_t) && sizeof(int_least32_t) >= sizeof(int32_t) && sizeof(int_least64_t) >= sizeof(int64_t), "least signed widths");
    _Static_assert(sizeof(uint_least8_t) >= sizeof(uint8_t) && sizeof(uint_least16_t) >= sizeof(uint16_t) && sizeof(uint_least32_t) >= sizeof(uint32_t) && sizeof(uint_least64_t) >= sizeof(uint64_t), "least unsigned widths");
    _Static_assert((intmax_t)INT_LEAST8_MIN <= (intmax_t)INT8_MIN && (intmax_t)INT_LEAST8_MAX >= (intmax_t)INT8_MAX && (uintmax_t)UINT_LEAST8_MAX >= (uintmax_t)UINT8_MAX, "least8 range");
    _Static_assert((intmax_t)INT_LEAST16_MIN <= (intmax_t)INT16_MIN && (intmax_t)INT_LEAST16_MAX >= (intmax_t)INT16_MAX && (uintmax_t)UINT_LEAST16_MAX >= (uintmax_t)UINT16_MAX, "least16 range");
    _Static_assert((intmax_t)INT_LEAST32_MIN <= (intmax_t)INT32_MIN && (intmax_t)INT_LEAST32_MAX >= (intmax_t)INT32_MAX && (uintmax_t)UINT_LEAST32_MAX >= (uintmax_t)UINT32_MAX, "least32 range");
    _Static_assert((intmax_t)INT_LEAST64_MIN <= (intmax_t)INT64_MIN && (intmax_t)INT_LEAST64_MAX >= (intmax_t)INT64_MAX && (uintmax_t)UINT_LEAST64_MAX >= (uintmax_t)UINT64_MAX, "least64 range");
    return 0;
}
#elif BUSTER_CASE == 4
int main(void)
{
    _Static_assert(sizeof(int_fast8_t) >= sizeof(int8_t) && sizeof(int_fast16_t) >= sizeof(int16_t) && sizeof(int_fast32_t) >= sizeof(int32_t) && sizeof(int_fast64_t) >= sizeof(int64_t), "fast signed minimum widths");
    _Static_assert(sizeof(uint_fast8_t) >= sizeof(uint8_t) && sizeof(uint_fast16_t) >= sizeof(uint16_t) && sizeof(uint_fast32_t) >= sizeof(uint32_t) && sizeof(uint_fast64_t) >= sizeof(uint64_t), "fast unsigned minimum widths");
    _Static_assert((intmax_t)INT_FAST8_MIN <= (intmax_t)INT8_MIN && (intmax_t)INT_FAST8_MAX >= (intmax_t)INT8_MAX && (uintmax_t)UINT_FAST8_MAX >= (uintmax_t)UINT8_MAX, "fast8 range");
    _Static_assert((intmax_t)INT_FAST16_MIN <= (intmax_t)INT16_MIN && (intmax_t)INT_FAST16_MAX >= (intmax_t)INT16_MAX && (uintmax_t)UINT_FAST16_MAX >= (uintmax_t)UINT16_MAX, "fast16 range");
    _Static_assert((intmax_t)INT_FAST32_MIN <= (intmax_t)INT32_MIN && (intmax_t)INT_FAST32_MAX >= (intmax_t)INT32_MAX && (uintmax_t)UINT_FAST32_MAX >= (uintmax_t)UINT32_MAX, "fast32 range");
    _Static_assert((intmax_t)INT_FAST64_MIN <= (intmax_t)INT64_MIN && (intmax_t)INT_FAST64_MAX >= (intmax_t)INT64_MAX && (uintmax_t)UINT_FAST64_MAX >= (uintmax_t)UINT64_MAX, "fast64 range");
    return 0;
}
#elif BUSTER_CASE == 5
int main(void)
{
    _Static_assert(sizeof(intmax_t) >= sizeof(int64_t) && sizeof(uintmax_t) >= sizeof(uint64_t), "intmax widths");
    _Static_assert(INTMAX_MIN <= INT64_MIN && INTMAX_MAX >= INT64_MAX, "intmax signed range");
    _Static_assert(UINTMAX_MAX >= UINT64_MAX && INTMAX_MIN < 0 && INTMAX_MAX > 0, "intmax limits");
    intmax_t s = INTMAX_MIN;
    uintmax_t u = UINTMAX_MAX;
    return (s < 0 && u != (uintmax_t)0 && s <= INT64_MIN && u >= UINT64_MAX) ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    _Static_assert(INTPTR_MIN < 0 && INTPTR_MAX > 0 && UINTPTR_MAX > (uintptr_t)0, "pointer integer limits");
    int value = 17;
    void *p = &value;
    uintptr_t u = (uintptr_t)p;
    intptr_t s = (intptr_t)p;
    return ((void *)u == p && (void *)s == p && *(int *)(void *)u == 17 && *(int *)(void *)s == 17) ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    _Static_assert((intmax_t)INT8_C(127) == (intmax_t)127 && (intmax_t)INT16_C(32767) == (intmax_t)32767, "signed 8/16 constants");
    _Static_assert((intmax_t)INT32_C(2147483647) == (intmax_t)2147483647 && (intmax_t)INT64_C(9223372036854775807) == (intmax_t)INT64_MAX, "signed 32/64 constants");
    _Static_assert((uintmax_t)UINT8_C(255) == (uintmax_t)255 && (uintmax_t)UINT16_C(65535) == (uintmax_t)65535, "unsigned 8/16 constants");
    _Static_assert((uintmax_t)UINT32_C(4294967295) == (uintmax_t)UINT32_MAX && (uintmax_t)UINT64_C(18446744073709551615) == (uintmax_t)UINT64_MAX, "unsigned 32/64 constants");
    int64_t s = INT64_C(9223372036854775807);
    uint64_t u = UINT64_C(18446744073709551615);
    return (s == INT64_MAX && u == UINT64_MAX) ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    _Static_assert(INTMAX_C(9223372036854775807) == INTMAX_MAX, "INTMAX_C");
    _Static_assert(UINTMAX_C(18446744073709551615) == UINTMAX_MAX, "UINTMAX_C");
    imaxdiv_t q = imaxdiv(INTMAX_C(100), INTMAX_C(7));
    char *end = 0;
    intmax_t a = strtoimax("-9223372036854775807", &end, 10);
    uintmax_t b = strtoumax("18446744073709551615", &end, 10);
    return (end != 0 && *end == '\0' && a == -INTMAX_MAX && b == UINTMAX_MAX && imaxabs(-INTMAX_C(42)) == 42 && q.quot == 14 && q.rem == 2) ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    char b[64];
    int8_t s8 = -1; int16_t s16 = -2; int32_t s32 = -3; int64_t s64 = -4;
    int ok = snprintf(b, sizeof b, "%" PRId8 " %" PRId16 " %" PRId32 " %" PRId64, s8, s16, s32, s64) > 0;
    ok = ok && strcmp(b, "-1 -2 -3 -4") == 0;
    ok = ok && snprintf(b, sizeof b, "%" PRIi8 " %" PRIi16 " %" PRIi32 " %" PRIi64, s8, s16, s32, s64) > 0;
    return (ok && strcmp(b, "-1 -2 -3 -4") == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    char b[64];
    uint8_t u8 = 10; uint16_t u16 = 11; uint32_t u32 = 12; uint64_t u64 = 13;
    int ok = snprintf(b, sizeof b, "%" PRIo8 " %" PRIo16 " %" PRIo32 " %" PRIo64, u8, u16, u32, u64) > 0 && strcmp(b, "12 13 14 15") == 0;
    ok = ok && snprintf(b, sizeof b, "%" PRIu8 " %" PRIu16 " %" PRIu32 " %" PRIu64, u8, u16, u32, u64) > 0 && strcmp(b, "10 11 12 13") == 0;
    ok = ok && snprintf(b, sizeof b, "%" PRIx8 " %" PRIx16 " %" PRIx32 " %" PRIx64, u8, u16, u32, u64) > 0 && strcmp(b, "a b c d") == 0;
    return (ok && snprintf(b, sizeof b, "%" PRIX8 " %" PRIX16 " %" PRIX32 " %" PRIX64, u8, u16, u32, u64) > 0 && strcmp(b, "A B C D") == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    char b[128];
    int_least8_t s8 = -1; int_least64_t s64 = -4;
    uint_least16_t u16 = 11; uint_least32_t u32 = 12;
    int ok = snprintf(b, sizeof b, "%" PRIdLEAST8 " %" PRIiLEAST64 " %" PRIuLEAST16 " %" PRIoLEAST32 " %" PRIxLEAST16 " %" PRIXLEAST32, s8, s64, u16, u32, u16, u32) > 0;
    return (ok && strcmp(b, "-1 -4 11 14 b C") == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    char b[128];
    int_fast8_t s8 = -1; int_fast64_t s64 = -4;
    uint_fast16_t u16 = 11; uint_fast32_t u32 = 12;
    int ok = snprintf(b, sizeof b, "%" PRIdFAST8 " %" PRIiFAST64 " %" PRIuFAST16 " %" PRIoFAST32 " %" PRIxFAST16 " %" PRIXFAST32, s8, s64, u16, u32, u16, u32) > 0;
    return (ok && strcmp(b, "-1 -4 11 14 b C") == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    char b[128];
    intmax_t sm = -42; uintmax_t um = 42;
    intptr_t sp = -7; uintptr_t up = 7;
    int ok = snprintf(b, sizeof b, "%" PRIdMAX " %" PRIiMAX " %" PRIoMAX " %" PRIuMAX " %" PRIxMAX " %" PRIXMAX, sm, sm, um, um, um, um) > 0 && strcmp(b, "-42 -42 52 42 2a 2A") == 0;
    ok = ok && snprintf(b, sizeof b, "%" PRIdPTR " %" PRIiPTR " %" PRIoPTR " %" PRIuPTR " %" PRIxPTR " %" PRIXPTR, sp, sp, up, up, up, up) > 0 && strcmp(b, "-7 -7 7 7 7 7") == 0;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int8_t s8 = 0; int16_t s16 = 0; int32_t s32 = 0; int64_t s64 = 0;
    uint8_t u8 = 0; uint16_t u16 = 0; uint32_t u32 = 0; uint64_t u64 = 0;
    int ok = sscanf("-1 -2 -3 -4", "%" SCNd8 " %" SCNd16 " %" SCNi32 " %" SCNi64, &s8, &s16, &s32, &s64) == 4;
    ok = ok && s8 == -1 && s16 == -2 && s32 == -3 && s64 == -4;
    ok = ok && sscanf("12 11 2a 2a", "%" SCNo8 " %" SCNu16 " %" SCNx32 " %" SCNx64, &u8, &u16, &u32, &u64) == 4 && u8 == (uint8_t)10 && u16 == (uint16_t)11 && u32 == (uint32_t)42 && u64 == (uint64_t)42;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    int_least8_t l8 = 0; int_least16_t l16 = 0; uint_least32_t lu32 = 0; uint_least64_t lu64 = 0;
    int_fast8_t f8 = 0; int_fast16_t f16 = 0; uint_fast32_t fu32 = 0; uint_fast64_t fu64 = 0;
    int ok = sscanf("-1 -2 12 2a", "%" SCNdLEAST8 " %" SCNdLEAST16 " %" SCNuLEAST32 " %" SCNxLEAST64, &l8, &l16, &lu32, &lu64) == 4;
    ok = ok && l8 == -1 && l16 == -2 && lu32 == (uint_least32_t)12 && lu64 == (uint_least64_t)42;
    ok = ok && sscanf("-3 -4 13 2b", "%" SCNdFAST8 " %" SCNiFAST16 " %" SCNoFAST32 " %" SCNxFAST64, &f8, &f16, &fu32, &fu64) == 4;
    ok = ok && f8 == -3 && f16 == -4 && fu32 == (uint_fast32_t)11 && fu64 == (uint_fast64_t)43;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    intmax_t sm1 = 0; intmax_t sm2 = 0; uintmax_t um1 = 0; uintmax_t um2 = 0; uintmax_t um3 = 0;
    intptr_t sp1 = 0; intptr_t sp2 = 0; uintptr_t up1 = 0; uintptr_t up2 = 0; uintptr_t up3 = 0;
    int ok = sscanf("-1 -2 13 12 2a", "%" SCNdMAX " %" SCNiMAX " %" SCNoMAX " %" SCNuMAX " %" SCNxMAX, &sm1, &sm2, &um1, &um2, &um3) == 5;
    ok = ok && sm1 == -1 && sm2 == -2 && um1 == (uintmax_t)11 && um2 == (uintmax_t)12 && um3 == (uintmax_t)42;
    ok = ok && sscanf("-3 -4 13 15 2b", "%" SCNdPTR " %" SCNiPTR " %" SCNoPTR " %" SCNuPTR " %" SCNxPTR, &sp1, &sp2, &up1, &up2, &up3) == 5;
    ok = ok && sp1 == -3 && sp2 == -4 && up1 == (uintptr_t)11 && up2 == (uintptr_t)15 && up3 == (uintptr_t)43;
    return ok ? 0 : 1;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
