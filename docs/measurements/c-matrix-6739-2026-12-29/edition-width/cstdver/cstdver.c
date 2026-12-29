// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 integer limits and width controls (#6739), built with -std=c23 -DBUSTER_CASE=1..16.

#if BUSTER_CASE == 1
_Static_assert(__STDC__ == 1 && __STDC_VERSION__ == 202311L, "C23 version macros");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 2
#include <limits.h>
_Static_assert(CHAR_BIT == 8 && CHAR_WIDTH == CHAR_BIT, "CHAR_BIT and CHAR_WIDTH");
_Static_assert(BOOL_WIDTH == 1, "BOOL_WIDTH");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 3
#include <limits.h>
_Static_assert(SCHAR_WIDTH == sizeof(signed char) * CHAR_BIT, "SCHAR_WIDTH");
_Static_assert(UCHAR_WIDTH == sizeof(unsigned char) * CHAR_BIT, "UCHAR_WIDTH");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 4
#include <limits.h>
_Static_assert(SHRT_WIDTH == sizeof(short) * CHAR_BIT, "SHRT_WIDTH");
_Static_assert(USHRT_WIDTH == sizeof(unsigned short) * CHAR_BIT, "USHRT_WIDTH");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 5
#include <limits.h>
_Static_assert(INT_WIDTH == sizeof(int) * CHAR_BIT, "INT_WIDTH");
_Static_assert(UINT_WIDTH == sizeof(unsigned int) * CHAR_BIT, "UINT_WIDTH");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 6
#include <limits.h>
_Static_assert(LONG_WIDTH == sizeof(long) * CHAR_BIT, "LONG_WIDTH");
_Static_assert(ULONG_WIDTH == sizeof(unsigned long) * CHAR_BIT, "ULONG_WIDTH");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 7
#include <limits.h>
_Static_assert(LLONG_WIDTH == sizeof(long long) * CHAR_BIT, "LLONG_WIDTH");
_Static_assert(ULLONG_WIDTH == sizeof(unsigned long long) * CHAR_BIT, "ULLONG_WIDTH");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 8
#include <limits.h>
#include <stdint.h>
_Static_assert(INT8_WIDTH == sizeof(int8_t) * CHAR_BIT && UINT8_WIDTH == sizeof(uint8_t) * CHAR_BIT && INT16_WIDTH == sizeof(int16_t) * CHAR_BIT && UINT16_WIDTH == sizeof(uint16_t) * CHAR_BIT, "fixed 8/16-bit widths");
_Static_assert(INT32_WIDTH == sizeof(int32_t) * CHAR_BIT && UINT32_WIDTH == sizeof(uint32_t) * CHAR_BIT && INT64_WIDTH == sizeof(int64_t) * CHAR_BIT && UINT64_WIDTH == sizeof(uint64_t) * CHAR_BIT, "fixed 32/64-bit widths");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 9
#include <limits.h>
#include <stdint.h>
_Static_assert(INT_LEAST8_WIDTH == sizeof(int_least8_t) * CHAR_BIT && UINT_LEAST8_WIDTH == sizeof(uint_least8_t) * CHAR_BIT && INT_LEAST16_WIDTH == sizeof(int_least16_t) * CHAR_BIT && UINT_LEAST16_WIDTH == sizeof(uint_least16_t) * CHAR_BIT, "least 8/16-bit widths");
_Static_assert(INT_LEAST32_WIDTH == sizeof(int_least32_t) * CHAR_BIT && UINT_LEAST32_WIDTH == sizeof(uint_least32_t) * CHAR_BIT && INT_LEAST64_WIDTH == sizeof(int_least64_t) * CHAR_BIT && UINT_LEAST64_WIDTH == sizeof(uint_least64_t) * CHAR_BIT, "least 32/64-bit widths");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 10
#include <limits.h>
#include <stdint.h>
_Static_assert(INT_FAST8_WIDTH == sizeof(int_fast8_t) * CHAR_BIT && UINT_FAST8_WIDTH == sizeof(uint_fast8_t) * CHAR_BIT && INT_FAST16_WIDTH == sizeof(int_fast16_t) * CHAR_BIT && UINT_FAST16_WIDTH == sizeof(uint_fast16_t) * CHAR_BIT, "fast 8/16-bit widths");
_Static_assert(INT_FAST32_WIDTH == sizeof(int_fast32_t) * CHAR_BIT && UINT_FAST32_WIDTH == sizeof(uint_fast32_t) * CHAR_BIT && INT_FAST64_WIDTH == sizeof(int_fast64_t) * CHAR_BIT && UINT_FAST64_WIDTH == sizeof(uint_fast64_t) * CHAR_BIT, "fast 32/64-bit widths");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 11
#include <limits.h>
#include <stdint.h>
_Static_assert(INTMAX_WIDTH == sizeof(intmax_t) * CHAR_BIT && UINTMAX_WIDTH == sizeof(uintmax_t) * CHAR_BIT, "intmax_t widths");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 12
#include <limits.h>
#include <stdint.h>
_Static_assert(INTPTR_WIDTH == sizeof(intptr_t) * CHAR_BIT && UINTPTR_WIDTH == sizeof(uintptr_t) * CHAR_BIT, "intptr_t widths");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 13
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
_Static_assert(PTRDIFF_WIDTH == sizeof(ptrdiff_t) * CHAR_BIT, "PTRDIFF_WIDTH");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 14
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
_Static_assert(SIZE_WIDTH == sizeof(size_t) * CHAR_BIT, "SIZE_WIDTH");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 15
#include <limits.h>
#include <signal.h>
#include <stdint.h>
_Static_assert(SIG_ATOMIC_WIDTH == sizeof(sig_atomic_t) * CHAR_BIT, "SIG_ATOMIC_WIDTH");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 16
#include <limits.h>
#include <stdint.h>
#include <wchar.h>
_Static_assert(WCHAR_WIDTH == sizeof(wchar_t) * CHAR_BIT, "WCHAR_WIDTH");
_Static_assert(WINT_WIDTH == sizeof(wint_t) * CHAR_BIT, "WINT_WIDTH");
int main(void)
{
    return 0;
}
#else
#error "BUSTER_CASE must be an integer from 1 to 16"
#endif
