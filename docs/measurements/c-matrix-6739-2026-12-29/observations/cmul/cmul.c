// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplemental differential controls for #6739, selected with -DBUSTER_CASE=1..16:
// 1-4 _mm_mullo_epi16; 5-8 _mm_mulhi_epi16; 9-12 _mm_mulhi_epu16; 13-16 _mm_mul_epu32.

#include <emmintrin.h>

_Static_assert(sizeof(short) == 2 && sizeof(int) == 4 && sizeof(long) == 8, "LP64 widths");
_Static_assert(sizeof(__m128i) == 16, "SSE2 vector width");

#if BUSTER_CASE == 1
int main(void)
{
    volatile short va[8] = { 0, 1, -1, 2, -2, 32767, -32768, 12345 }, vb[8] = { -32768, 0, 32767, 3, -3, -1, -32768, 67 };
    _Alignas(16) const short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mullo_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)((unsigned int)((int)a[i] * (int)b[i]) & 0xffffu)); }
    return bad != 0;
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile short va[8] = { -32768, -32768, -32768, 32767, 32767, -1, -1, 0 }, vb[8] = { -32768, 32767, -1, 32767, -1, -1, 32767, -32768 };
    _Alignas(16) const short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mullo_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)((unsigned int)((int)a[i] * (int)b[i]) & 0xffffu)); }
    return bad != 0;
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile short va[8] = { 128, 256, -128, -256, 32767, -32768, 0, -1 }, vb[8] = { 256, 256, 256, 256, 2, 2, -32768, 32767 };
    _Alignas(16) const short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mullo_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)((unsigned int)((int)a[i] * (int)b[i]) & 0xffffu)); }
    return bad != 0;
}
#elif BUSTER_CASE == 4
int main(void)
{
    volatile short va[8] = { 3, -5, 7, -11, 13, -17, 19, -23 }, vb[8] = { 32767, -32768, 0, 32767, -32768, 1, -1, 0 };
    _Alignas(16) const short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mullo_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)((unsigned int)((int)a[i] * (int)b[i]) & 0xffffu)); }
    return bad != 0;
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile short va[8] = { 0, 1, -1, 32767, -32768, 1000, -1000, 12345 }, vb[8] = { -32768, 32767, 32767, 32767, -32768, 1000, 1000, -67 };
    _Alignas(16) const short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mulhi_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)((unsigned int)((int)a[i] * (int)b[i]) >> 16)); }
    return bad != 0;
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile short va[8] = { -32768, -32768, -32768, 32767, 32767, 32767, -1, 1 }, vb[8] = { -32768, 32767, -1, 32767, -1, -32768, 0, 0 };
    _Alignas(16) const short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mulhi_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)((unsigned int)((int)a[i] * (int)b[i]) >> 16)); }
    return bad != 0;
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile short va[8] = { 0x1234, -0x2345, 0x3456, -0x4567, 0x5678, -0x6789, 0x7fff, -0x8000 }, vb[8] = { 0x1111, 0x2222, -0x3333, -0x4444, 0, 0x6666, 0x7fff, -0x8000 };
    _Alignas(16) const short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mulhi_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)((unsigned int)((int)a[i] * (int)b[i]) >> 16)); }
    return bad != 0;
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile short va[8] = { 1000, -1000, 12345, -23456, 32767, -32768, 1, -1 }, vb[8] = { 2000, 3000, -7654, 12345, 10000, -10000, 0, 32767 };
    _Alignas(16) const short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mulhi_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)((unsigned int)((int)a[i] * (int)b[i]) >> 16)); }
    return bad != 0;
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile unsigned short va[8] = { 0u, 1u, 0xffffu, 0x8000u, 0x7fffu, 0xffffu, 0x1234u, 0x8001u }, vb[8] = { 0xffffu, 0xffffu, 0xffffu, 0x8000u, 0x8000u, 0x8000u, 0xffffu, 1u };
    _Alignas(16) const unsigned short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mulhi_epu16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)(((unsigned int)a[i] * (unsigned int)b[i]) >> 16)); }
    return bad != 0;
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile unsigned short va[8] = { 0xffffu, 0xffffu, 0xffffu, 0x8000u, 0x7fffu, 1u, 0xffffu, 0u }, vb[8] = { 0xffffu, 0xffffu, 0x8000u, 0x8000u, 0x7fffu, 0xffffu, 1u, 0xffffu };
    _Alignas(16) const unsigned short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mulhi_epu16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)(((unsigned int)a[i] * (unsigned int)b[i]) >> 16)); }
    return bad != 0;
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile unsigned short va[8] = { 0x1234u, 0x2345u, 0x3456u, 0x4567u, 0x5678u, 0x6789u, 0x7fffu, 0xffffu }, vb[8] = { 0x9abcu, 0x1111u, 0xfedcu, 0x2222u, 0u, 0x3333u, 0x7fffu, 0xffffu };
    _Alignas(16) const unsigned short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mulhi_epu16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)(((unsigned int)a[i] * (unsigned int)b[i]) >> 16)); }
    return bad != 0;
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile unsigned short va[8] = { 0x0100u, 0xffffu, 0x8000u, 0x7fffu, 0x0001u, 0x4000u, 0xffffu, 0x1234u }, vb[8] = { 0x0101u, 0x0002u, 0x8000u, 0x8001u, 0xffffu, 0x0004u, 0x0000u, 0xffffu };
    _Alignas(16) const unsigned short a[8] = { va[0], va[1], va[2], va[3], va[4], va[5], va[6], va[7] }, b[8] = { vb[0], vb[1], vb[2], vb[3], vb[4], vb[5], vb[6], vb[7] };
    _Alignas(16) unsigned short out[8];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mulhi_epu16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 8; i += 1) { bad |= (out[i] != (unsigned short)(((unsigned int)a[i] * (unsigned int)b[i]) >> 16)); }
    return bad != 0;
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile unsigned int va[4] = { 0u, 0xdeadbeefu, 1u, 0xffffffffu }, vb[4] = { 0xffffffffu, 0x12345678u, 0xffffffffu, 0xdeadbeefu };
    _Alignas(16) const unsigned int a[4] = { va[0], va[1], va[2], va[3] }, b[4] = { vb[0], vb[1], vb[2], vb[3] };
    _Alignas(16) unsigned long out[2];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mul_epu32(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 2; i += 1) { bad |= (out[i] != (unsigned long)a[2 * i] * (unsigned long)b[2 * i]); }
    return bad != 0;
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile unsigned int va[4] = { 0xffffffffu, 0u, 0xffffffffu, 0x22222222u }, vb[4] = { 0xffffffffu, 0x33333333u, 0x80000000u, 0x44444444u };
    _Alignas(16) const unsigned int a[4] = { va[0], va[1], va[2], va[3] }, b[4] = { vb[0], vb[1], vb[2], vb[3] };
    _Alignas(16) unsigned long out[2];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mul_epu32(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 2; i += 1) { bad |= (out[i] != (unsigned long)a[2 * i] * (unsigned long)b[2 * i]); }
    return bad != 0;
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile unsigned int va[4] = { 0x80000000u, 0xffffffffu, 0x7fffffffu, 0u }, vb[4] = { 2u, 0u, 0xffffffffu, 0xffffffffu };
    _Alignas(16) const unsigned int a[4] = { va[0], va[1], va[2], va[3] }, b[4] = { vb[0], vb[1], vb[2], vb[3] };
    _Alignas(16) unsigned long out[2];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mul_epu32(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 2; i += 1) { bad |= (out[i] != (unsigned long)a[2 * i] * (unsigned long)b[2 * i]); }
    return bad != 0;
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile unsigned int va[4] = { 0x80000001u, 0xaaaaaaaau, 0u, 0xbbbbbbbbu }, vb[4] = { 0xffffffffu, 0x11111111u, 0x12345678u, 0x22222222u };
    _Alignas(16) const unsigned int a[4] = { va[0], va[1], va[2], va[3] }, b[4] = { vb[0], vb[1], vb[2], vb[3] };
    _Alignas(16) unsigned long out[2];
    int bad = 0;
    _mm_storeu_si128((__m128i *)(void *)out, _mm_mul_epu32(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    for (int i = 0; i < 2; i += 1) { bad |= (out[i] != (unsigned long)a[2 * i] * (unsigned long)b[2 * i]); }
    return bad != 0;
}
#else
#error "BUSTER_CASE must select 1..16"
#endif
