// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplemental SSE2 saturating-subtract controls (#6739): build with
// -DBUSTER_CASE=1..16. Cases 1-4 use _mm_subs_epi8, 5-8 _mm_subs_epi16,
// 9-12 _mm_subs_epu8, and 13-16 _mm_subs_epu16; each returns 0 only when
// every lane matches its scalar saturation reference.

#include <emmintrin.h>

_Static_assert(sizeof(short) == 2 && sizeof(int) == 4, "expected 16-bit short and 32-bit int");

#if BUSTER_CASE == 1
int main(void)
{
    volatile signed char src[32] = { 127, -128, 127, -128, 0, 0, -1, -2, 126, 127, -128, -127, 100, -100, -100, 42, -128, 127, 0, 0, -128, 127, 127, 127, -1, 1, -1, 0, -28, 28, 29, 42 };
    _Alignas(16) signed char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epi8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 16; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < -128 ? -128 : (d > 127 ? 127 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile signed char src[32] = { 0, 1, -1, 127, -128, 127, -128, 100, -100, 64, -64, 5, -5, 126, -127, 0, 127, -128, 1, -1, 0, 127, -128, 100, -100, -64, 64, -128, 127, 126, -127, 0 };
    _Alignas(16) signed char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epi8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 16; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < -128 ? -128 : (d > 127 ? 127 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile signed char src[32] = { 127, 127, 127, -128, -128, -128, 50, -50, 90, -90, 120, -120, 1, -1, 126, -126, -127, -126, 1, 126, 127, -1, -100, 100, -100, 100, -10, 10, -128, 127, -2, 2 };
    _Alignas(16) signed char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epi8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 16; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < -128 ? -128 : (d > 127 ? 127 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    volatile signed char src[32] = { 127, -128, 100, -100, 0, 1, -1, 127, -128, 50, -50, 10, -10, 126, -127, 64, 0, 0, -28, 28, 127, -127, 127, 1, -1, -50, 50, -100, 100, -1, 1, -63 };
    _Alignas(16) signed char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epi8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 16; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < -128 ? -128 : (d > 127 ? 127 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile signed short src[16] = { 32767, -32768, 32767, -32768, 0, 0, -2, 32766, -32768, 32767, 0, 0, -32768, 32767, 32767, -1 };
    _Alignas(16) signed short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 8; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < -32768 ? -32768 : (d > 32767 ? 32767 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile signed short src[16] = { 0, 1, -1, 10000, -10000, 32767, -32768, -32767, 32767, -32768, 1, -30000, 30000, 32767, -32768, 0 };
    _Alignas(16) signed short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 8; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < -32768 ? -32768 : (d > 32767 ? 32767 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile signed short src[16] = { 32767, 32767, -32768, -32768, 20000, -20000, 32767, -32768, -32767, 0, 32766, -1, -20000, 20000, 1, -1 };
    _Alignas(16) signed short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 8; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < -32768 ? -32768 : (d > 32767 ? 32767 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile signed short src[16] = { 32767, -32768, 30000, -30000, 12345, -12345, 32767, -32768, -1, 1, -2767, 2767, -12345, 12345, 0, 0 };
    _Alignas(16) signed short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 8; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < -32768 ? -32768 : (d > 32767 ? 32767 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile unsigned char src[32] = { 0, 255, 0, 255, 100, 1, 128, 200, 50, 255, 10, 0, 254, 127, 128, 250, 255, 0, 0, 255, 100, 2, 127, 201, 50, 0, 11, 1, 253, 128, 129, 100 };
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 16; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < 0 ? 0 : (d > 255 ? 255 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile unsigned char src[32] = { 255, 255, 0, 1, 128, 127, 64, 192, 10, 20, 30, 40, 250, 100, 200, 255, 254, 255, 1, 1, 127, 128, 65, 63, 0, 30, 29, 41, 250, 0, 199, 128 };
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 16; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < 0 ? 0 : (d > 255 ? 255 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile unsigned char src[32] = { 0, 1, 2, 9, 10, 127, 128, 200, 255, 255, 5, 6, 7, 8, 254, 100, 1, 2, 3, 10, 9, 128, 129, 255, 254, 255, 255, 6, 0, 100, 1, 0 };
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 16; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < 0 ? 0 : (d > 255 ? 255 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile unsigned char src[32] = { 0, 255, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 251, 1, 0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 255 };
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 16; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < 0 ? 0 : (d > 255 ? 255 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile unsigned short src[16] = { 0, 65535, 0, 65535, 1000, 1, 32768, 50000, 65535, 0, 0, 65535, 1000, 2, 32767, 50001 };
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epu16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 8; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < 0 ? 0 : (d > 65535 ? 65535 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile unsigned short src[16] = { 65535, 65535, 0, 1, 32768, 32767, 64000, 65000, 65534, 0, 1, 1, 32767, 32768, 1, 65001 };
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epu16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 8; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < 0 ? 0 : (d > 65535 ? 65535 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile unsigned short src[16] = { 0, 1, 2, 32767, 32768, 40000, 65535, 12345, 1, 2, 3, 32768, 32769, 65535, 0, 12345 };
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epu16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 8; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < 0 ? 0 : (d > 65535 ? 65535 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile unsigned short src[16] = { 0, 10, 100, 1000, 30000, 40000, 65535, 1234, 1, 0, 50, 100, 999, 40000, 0, 1235 };
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_subs_epu16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int ok = 1;
    for (int i = 0; i < 8; ++i) { int d = (int)a[i] - (int)b[i]; int r = d < 0 ? 0 : (d > 65535 ? 65535 : d); if ((int)out[i] != r) { ok = 0; } }
    return ok ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
