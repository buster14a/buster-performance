// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <emmintrin.h>

_Static_assert(sizeof(__m128i) == 16, "SSE2 vector width");
_Static_assert(sizeof(short) == 2 && sizeof(int) == 4 && sizeof(unsigned) == 4 && sizeof(unsigned long long) == 8, "LP64 widths");

#if !defined(BUSTER_CASE)
#error "BUSTER_CASE must be in 1..16"
#elif BUSTER_CASE == 1
int main(void)
{
    _Alignas(16) volatile unsigned char s[32] = { 0, 0, 0, 0, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 0, 0, 0, 0, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255 };
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = s[i]; b[i] = s[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_avg_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) bad |= (unsigned)out[i] != (((unsigned)a[i] + (unsigned)b[i] + 1u) >> 1);
    return bad != 0;
}
#elif BUSTER_CASE == 2
int main(void)
{
    _Alignas(16) volatile unsigned char s[32] = { 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0 };
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = s[i]; b[i] = s[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_avg_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) bad |= (unsigned)out[i] != (((unsigned)a[i] + (unsigned)b[i] + 1u) >> 1);
    return bad != 0;
}
#elif BUSTER_CASE == 3
int main(void)
{
    _Alignas(16) volatile unsigned char s[32] = { 0, 0, 1, 1, 2, 254, 255, 255, 127, 128, 128, 129, 128, 1, 0, 253, 0, 1, 0, 2, 1, 255, 254, 255, 128, 127, 128, 128, 129, 254, 255, 252 };
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = s[i]; b[i] = s[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_avg_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) bad |= (unsigned)out[i] != (((unsigned)a[i] + (unsigned)b[i] + 1u) >> 1);
    return bad != 0;
}
#elif BUSTER_CASE == 4
int main(void)
{
    _Alignas(16) volatile unsigned char s[32] = { 0, 17, 255, 64, 128, 200, 3, 250, 127, 33, 192, 5, 99, 222, 1, 176, 255, 200, 1, 191, 127, 55, 252, 7, 128, 224, 63, 251, 156, 33, 254, 79 };
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = s[i]; b[i] = s[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_avg_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) bad |= (unsigned)out[i] != (((unsigned)a[i] + (unsigned)b[i] + 1u) >> 1);
    return bad != 0;
}
#elif BUSTER_CASE == 5
int main(void)
{
    _Alignas(16) volatile unsigned short s[16] = { 0, 0, 0, 0, 65535, 65535, 65535, 65535, 0, 0, 0, 0, 65535, 65535, 65535, 65535 };
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = s[i]; b[i] = s[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_avg_epu16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) bad |= (unsigned)out[i] != (((unsigned)a[i] + (unsigned)b[i] + 1u) >> 1);
    return bad != 0;
}
#elif BUSTER_CASE == 6
int main(void)
{
    _Alignas(16) volatile unsigned short s[16] = { 0, 65535, 0, 65535, 0, 65535, 0, 65535, 65535, 0, 65535, 0, 65535, 0, 65535, 0 };
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = s[i]; b[i] = s[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_avg_epu16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) bad |= (unsigned)out[i] != (((unsigned)a[i] + (unsigned)b[i] + 1u) >> 1);
    return bad != 0;
}
#elif BUSTER_CASE == 7
int main(void)
{
    _Alignas(16) volatile unsigned short s[16] = { 0, 1, 2, 32767, 32768, 65534, 65535, 65533, 2, 2, 1, 32768, 32767, 65535, 65534, 65534 };
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = s[i]; b[i] = s[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_avg_epu16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) bad |= (unsigned)out[i] != (((unsigned)a[i] + (unsigned)b[i] + 1u) >> 1);
    return bad != 0;
}
#elif BUSTER_CASE == 8
int main(void)
{
    _Alignas(16) volatile unsigned short s[16] = { 0, 17, 65535, 4096, 32768, 50000, 1, 65534, 65535, 40000, 1, 60000, 32767, 15535, 65534, 1 };
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = s[i]; b[i] = s[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_avg_epu16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) bad |= (unsigned)out[i] != (((unsigned)a[i] + (unsigned)b[i] + 1u) >> 1);
    return bad != 0;
}
#elif BUSTER_CASE == 9
int main(void)
{
    _Alignas(16) volatile unsigned char s[32] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 };
    _Alignas(16) unsigned char a[16], b[16]; _Alignas(16) unsigned long long out[2];
    for (int i = 0; i < 16; ++i) { a[i] = s[i]; b[i] = s[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_sad_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    unsigned long long ref[2] = { 0, 0 };
    for (int i = 0; i < 16; ++i) ref[i / 8] += (unsigned)(a[i] > b[i] ? a[i] - b[i] : b[i] - a[i]);
    return (out[0] != ref[0]) | (out[1] != ref[1]);
}
#elif BUSTER_CASE == 10
int main(void)
{
    _Alignas(16) volatile unsigned char s[32] = { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    _Alignas(16) unsigned char a[16], b[16]; _Alignas(16) unsigned long long out[2];
    for (int i = 0; i < 16; ++i) { a[i] = s[i]; b[i] = s[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_sad_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    unsigned long long ref[2] = { 0, 0 };
    for (int i = 0; i < 16; ++i) ref[i / 8] += (unsigned)(a[i] > b[i] ? a[i] - b[i] : b[i] - a[i]);
    return (out[0] != ref[0]) | (out[1] != ref[1]);
}
#elif BUSTER_CASE == 11
int main(void)
{
    _Alignas(16) volatile unsigned char s[32] = { 0, 255, 1, 254, 128, 127, 64, 192, 255, 0, 127, 128, 63, 128, 200, 55, 0, 255, 1, 254, 128, 127, 64, 192, 255, 0, 127, 128, 63, 128, 200, 55 };
    _Alignas(16) unsigned char a[16], b[16]; _Alignas(16) unsigned long long out[2];
    for (int i = 0; i < 16; ++i) { a[i] = s[i]; b[i] = s[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_sad_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    unsigned long long ref[2] = { 0, 0 };
    for (int i = 0; i < 16; ++i) ref[i / 8] += (unsigned)(a[i] > b[i] ? a[i] - b[i] : b[i] - a[i]);
    return (out[0] != ref[0]) | (out[1] != ref[1]);
}
#elif BUSTER_CASE == 12
int main(void)
{
    _Alignas(16) volatile unsigned char s[32] = { 0, 255, 128, 127, 1, 254, 64, 192, 255, 0, 128, 127, 200, 100, 5, 250, 255, 0, 127, 128, 254, 1, 192, 64, 0, 1, 129, 126, 100, 200, 250, 5 };
    _Alignas(16) unsigned char a[16], b[16]; _Alignas(16) unsigned long long out[2];
    for (int i = 0; i < 16; ++i) { a[i] = s[i]; b[i] = s[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_sad_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    unsigned long long ref[2] = { 0, 0 };
    for (int i = 0; i < 16; ++i) ref[i / 8] += (unsigned)(a[i] > b[i] ? a[i] - b[i] : b[i] - a[i]);
    return (out[0] != ref[0]) | (out[1] != ref[1]);
}
#elif BUSTER_CASE == 13
int main(void)
{
    _Alignas(16) volatile signed short s[16] = { 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767 };
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) int out[4];
    for (int i = 0; i < 8; ++i) { a[i] = s[i]; b[i] = s[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_madd_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 4; ++i) bad |= (unsigned)out[i] != ((unsigned)((int)a[2 * i] * (int)b[2 * i]) + (unsigned)((int)a[2 * i + 1] * (int)b[2 * i + 1]));
    return bad != 0;
}
#elif BUSTER_CASE == 14
int main(void)
{
    _Alignas(16) volatile signed short s[16] = { -32768, -32768, -32768, -32768, -32768, -32768, -32768, -32768, -32768, -32768, -32768, -32768, -32768, -32768, -32768, -32768 };
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) int out[4];
    for (int i = 0; i < 8; ++i) { a[i] = s[i]; b[i] = s[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_madd_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 4; ++i) bad |= (unsigned)out[i] != ((unsigned)((int)a[2 * i] * (int)b[2 * i]) + (unsigned)((int)a[2 * i + 1] * (int)b[2 * i + 1]));
    return bad != 0;
}
#elif BUSTER_CASE == 15
int main(void)
{
    _Alignas(16) volatile signed short s[16] = { -32768, -32768, 32767, -32768, 32767, 32767, -32768, -32768, 32767, -32768, 32767, -32768, 32767, 32767, 32767, 32767 };
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) int out[4];
    for (int i = 0; i < 8; ++i) { a[i] = s[i]; b[i] = s[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_madd_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 4; ++i) bad |= (unsigned)out[i] != ((unsigned)((int)a[2 * i] * (int)b[2 * i]) + (unsigned)((int)a[2 * i + 1] * (int)b[2 * i + 1]));
    return bad != 0;
}
#elif BUSTER_CASE == 16
int main(void)
{
    _Alignas(16) volatile signed short s[16] = { 0, -1, 32767, -32768, 12345, -23456, 300, 300, -32768, 32767, -32768, 32767, -20000, -15000, -400, 500 };
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) int out[4];
    for (int i = 0; i < 8; ++i) { a[i] = s[i]; b[i] = s[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_madd_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    int bad = 0;
    for (int i = 0; i < 4; ++i) bad |= (unsigned)out[i] != ((unsigned)((int)a[2 * i] * (int)b[2 * i]) + (unsigned)((int)a[2 * i + 1] * (int)b[2 * i + 1]));
    return bad != 0;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
