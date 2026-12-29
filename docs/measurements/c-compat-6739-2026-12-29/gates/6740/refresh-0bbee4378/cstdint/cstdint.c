// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#if BUSTER_CASE == 1
int main(void)
{
    return !((sizeof(int8_t) * CHAR_BIT == 8) &&
             (sizeof(int16_t) * CHAR_BIT == 16) &&
             (sizeof(int32_t) * CHAR_BIT == 32) &&
             (sizeof(int64_t) * CHAR_BIT == 64) &&
             ((int8_t)-1 < 0) && ((int16_t)-1 < 0) &&
             ((int32_t)-1 < 0) && ((int64_t)-1 < 0));
}
#elif BUSTER_CASE == 2
int main(void)
{
    return !((sizeof(uint8_t) * CHAR_BIT == 8) && (sizeof(uint16_t) * CHAR_BIT == 16) &&
             (sizeof(uint32_t) * CHAR_BIT == 32) && (sizeof(uint64_t) * CHAR_BIT == 64) &&
             ((uint8_t)-1 > 0) && ((uint16_t)-1 > 0) && ((uint32_t)-1 > 0) && ((uint64_t)-1 > 0) &&
             (UINT8_MAX == (uint8_t)-1) && (UINT16_MAX == (uint16_t)-1) &&
             (UINT32_MAX == (uint32_t)-1) && (UINT64_MAX == (uint64_t)-1));
}
#elif BUSTER_CASE == 3
int main(void)
{
    int bad = 0;
#if INT8_MIN != (-127 - 1) || INT8_MAX != 127 || INT16_MIN != (-32767 - 1) || INT16_MAX != 32767 || INT32_MIN != (-2147483647L - 1) || INT32_MAX != 2147483647L || INT64_MIN != (-9223372036854775807LL - 1) || INT64_MAX != 9223372036854775807LL
    bad = 1;
#endif
    return bad;
}
#elif BUSTER_CASE == 4
int main(void)
{
    return !((sizeof(int_least8_t) * CHAR_BIT >= 8) && (sizeof(int_least16_t) * CHAR_BIT >= 16) &&
             (sizeof(int_least32_t) * CHAR_BIT >= 32) && (sizeof(int_least64_t) * CHAR_BIT >= 64) &&
             ((int_least8_t)-1 < 0) && ((int_least16_t)-1 < 0) && ((int_least32_t)-1 < 0) &&
             ((int_least64_t)-1 < 0) && (INT_LEAST8_MAX >= INT8_MAX) && (INT_LEAST16_MAX >= INT16_MAX) &&
             (INT_LEAST32_MAX >= INT32_MAX) && (INT_LEAST64_MAX >= INT64_MAX) &&
             (INT_LEAST8_MIN <= INT8_MIN) && (INT_LEAST16_MIN <= INT16_MIN) && (INT_LEAST32_MIN <= INT32_MIN) && (INT_LEAST64_MIN <= INT64_MIN));
}
#elif BUSTER_CASE == 5
int main(void)
{
    return !((sizeof(uint_least8_t) * CHAR_BIT >= 8) && (sizeof(uint_least16_t) * CHAR_BIT >= 16) &&
             (sizeof(uint_least32_t) * CHAR_BIT >= 32) && (sizeof(uint_least64_t) * CHAR_BIT >= 64) &&
             ((uint_least8_t)-1 > 0) && ((uint_least16_t)-1 > 0) && ((uint_least32_t)-1 > 0) && ((uint_least64_t)-1 > 0) &&
             (UINT_LEAST8_MAX >= UINT8_MAX) && (UINT_LEAST16_MAX >= UINT16_MAX) && (UINT_LEAST32_MAX >= UINT32_MAX) && (UINT_LEAST64_MAX >= UINT64_MAX) &&
             (UINT_LEAST8_MAX == (uint_least8_t)-1) && (UINT_LEAST16_MAX == (uint_least16_t)-1) && (UINT_LEAST32_MAX == (uint_least32_t)-1) && (UINT_LEAST64_MAX == (uint_least64_t)-1));
}
#elif BUSTER_CASE == 6
int main(void)
{
    return !((sizeof(int_fast8_t) * CHAR_BIT >= 8) && (sizeof(int_fast16_t) * CHAR_BIT >= 16) &&
             (sizeof(int_fast32_t) * CHAR_BIT >= 32) && (sizeof(int_fast64_t) * CHAR_BIT >= 64) &&
             ((int_fast8_t)-1 < 0) && ((int_fast16_t)-1 < 0) && ((int_fast32_t)-1 < 0) && ((int_fast64_t)-1 < 0) &&
             (INT_FAST8_MAX >= INT8_MAX) && (INT_FAST16_MAX >= INT16_MAX) && (INT_FAST32_MAX >= INT32_MAX) && (INT_FAST64_MAX >= INT64_MAX) &&
             (INT_FAST8_MIN <= INT8_MIN) && (INT_FAST16_MIN <= INT16_MIN) && (INT_FAST32_MIN <= INT32_MIN) && (INT_FAST64_MIN <= INT64_MIN));
}
#elif BUSTER_CASE == 7
int main(void)
{
    return !((sizeof(uint_fast8_t) * CHAR_BIT >= 8) && (sizeof(uint_fast16_t) * CHAR_BIT >= 16) &&
             (sizeof(uint_fast32_t) * CHAR_BIT >= 32) && (sizeof(uint_fast64_t) * CHAR_BIT >= 64) &&
             ((uint_fast8_t)-1 > 0) && ((uint_fast16_t)-1 > 0) && ((uint_fast32_t)-1 > 0) && ((uint_fast64_t)-1 > 0) &&
             (UINT_FAST8_MAX >= UINT8_MAX) && (UINT_FAST16_MAX >= UINT16_MAX) && (UINT_FAST32_MAX >= UINT32_MAX) && (UINT_FAST64_MAX >= UINT64_MAX) &&
             (UINT_FAST8_MAX == (uint_fast8_t)-1) && (UINT_FAST16_MAX == (uint_fast16_t)-1) && (UINT_FAST32_MAX == (uint_fast32_t)-1) && (UINT_FAST64_MAX == (uint_fast64_t)-1));
}
#elif BUSTER_CASE == 8
int main(void)
{
    return !((sizeof(intmax_t) * CHAR_BIT >= 64) && (sizeof(uintmax_t) * CHAR_BIT >= 64) &&
             ((intmax_t)-1 < 0) && ((uintmax_t)-1 > 0) && (UINTMAX_MAX == (uintmax_t)-1) &&
             (INTMAX_MAX >= INT64_MAX) && (INTMAX_MIN <= INT64_MIN) &&
             (UINTMAX_MAX >= UINT64_MAX) && ((uintmax_t)INTMAX_MAX < UINTMAX_MAX));
}
#elif BUSTER_CASE == 9
int main(void)
{
    return !(INT8_C(127) == INT8_MAX && INT16_C(32767) == INT16_MAX &&
             INT32_C(2147483647) == INT32_MAX && INT64_C(9223372036854775807) == INT64_MAX &&
             INT8_C(0) - 1 < 0 && INT16_C(0) - 1 < 0 && INT32_C(0) - 1 < 0 &&
             INT64_C(0) - 1 < 0 && INT8_C(1) == 1 && INT16_C(1) == 1 &&
             INT32_C(0) == 0 && INT64_C(0) == 0);
}
#elif BUSTER_CASE == 10
int main(void)
{
    return !(UINT8_C(255) == UINT8_MAX && UINT16_C(65535) == UINT16_MAX &&
             UINT32_C(4294967295) == UINT32_MAX && UINT64_C(18446744073709551615) == UINT64_MAX &&
             UINT8_C(0) == 0 && UINT16_C(0) == 0 && UINT32_C(0) == 0 && UINT64_C(0) == 0 &&
             UINT8_C(255) + 1 == 256 && UINT16_C(65535) + 1 == 65536 &&
             UINT32_C(4294967295) + 1 == 0 && UINT64_C(18446744073709551615) + 1 == 0);
}
#elif BUSTER_CASE == 11
int main(void)
{
    return !(INTMAX_C(9223372036854775807) == INTMAX_MAX &&
             UINTMAX_C(18446744073709551615) == UINTMAX_MAX &&
             INTMAX_C(0) - 1 < 0 && UINTMAX_C(0) - 1 > 0 &&
             INTMAX_C(0) == 0 && UINTMAX_C(0) == 0 &&
             UINTMAX_C(18446744073709551615) + 1 == 0);
}
#elif BUSTER_CASE == 12
int main(void)
{
    return !((int8_t)127 + (int8_t)1 == 128 && (int16_t)32767 + (int16_t)1 == 32768 && (uint8_t)255 + (uint8_t)1 == 256 &&
             (uint16_t)65535 + (uint16_t)1 == 65536 && (uint8_t)0 - (uint8_t)1 < 0 && (uint16_t)0 - (uint16_t)1 < 0 &&
             sizeof((uint8_t)1 + (uint8_t)1) == sizeof(int) && sizeof((uint16_t)1 + (uint16_t)1) == sizeof(int) &&
             INT8_C(0) - 1 < 0 && INT8_C(127) + 1 == 128 && UINT16_C(65535) + UINT16_C(1) == 65536 && (uint32_t)0 - (uint32_t)1 > 0 &&
             (uint64_t)0 - (uint64_t)1 > 0);
}
#elif BUSTER_CASE == 13
int main(void)
{
    return !((SIG_ATOMIC_MIN < 0 && SIG_ATOMIC_MIN == INT_MIN && SIG_ATOMIC_MAX == INT_MAX) ||
             (SIG_ATOMIC_MIN == 0 && (uintmax_t)SIG_ATOMIC_MAX == (uintmax_t)UINT_MAX));
}
#elif BUSTER_CASE == 14
int main(void)
{
    return !((sizeof(ptrdiff_t) * CHAR_BIT == 64) &&
             (PTRDIFF_MIN == (ptrdiff_t)(-9223372036854775807L - 1)) && (PTRDIFF_MAX == (ptrdiff_t)9223372036854775807L) &&
             (PTRDIFF_MIN < 0) && (PTRDIFF_MAX > 0) && ((ptrdiff_t)PTRDIFF_MIN == PTRDIFF_MIN) &&
             ((ptrdiff_t)PTRDIFF_MAX == PTRDIFF_MAX) && ((uintmax_t)PTRDIFF_MAX < UINTMAX_MAX));
}
#elif BUSTER_CASE == 15
int main(void)
{
    return !((sizeof(size_t) * CHAR_BIT == 64) && (SIZE_MAX == (size_t)-1) &&
             (SIZE_MAX == 18446744073709551615ULL) && ((size_t)-1 > 0) &&
             (SIZE_MAX == UINT64_MAX) && (SIZE_MAX > (size_t)PTRDIFF_MAX));
}
#elif BUSTER_CASE == 16
int main(void)
{
    int bad = 0;
#if INT8_MAX != 127 || INT16_MAX != 32767 || INT32_MAX != 2147483647 || INT64_MAX != 9223372036854775807LL || INT8_MIN != (-127 - 1) || INT16_MIN != (-32767 - 1) || INT32_MIN != (-2147483647 - 1) || INT64_MIN != (-9223372036854775807LL - 1) || UINT8_MAX != 255 || UINT16_MAX != 65535 || UINT32_MAX != 4294967295U || UINT64_MAX != 18446744073709551615ULL || INTMAX_MAX < INT64_MAX || UINTMAX_MAX < UINT64_MAX || INT_LEAST64_MAX < INT64_MAX || UINT_LEAST64_MAX < UINT64_MAX || INT_FAST64_MAX < INT64_MAX || UINT_FAST64_MAX < UINT64_MAX || PTRDIFF_MIN > -65535 || PTRDIFF_MAX < 65535 || SIZE_MAX < 65535 || !((SIG_ATOMIC_MIN == 0 && SIG_ATOMIC_MAX == UINT_MAX) || (SIG_ATOMIC_MIN == INT_MIN && SIG_ATOMIC_MAX == INT_MAX))
    bad = 1;
#endif
    return bad;
}
#else
#error "Define BUSTER_CASE to a value from 1 to 16"
#endif
