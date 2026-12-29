// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <emmintrin.h>
#include <stdint.h>

_Static_assert(sizeof(int16_t) == 2 && sizeof(uint8_t) == 1 && sizeof(__m128i) == 16, "expected x86-64 lane sizes");

#if BUSTER_CASE == 1
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) int16_t r[8]; int bad = 0;
    _Alignas(16) int16_t a[8] = { -32768, 32767, -1, s, 32767, -32768, 0, -s };
    _Alignas(16) int16_t b[8] = { 32767, -32768, 0, s, 32767 - s, -32768 + s, s, -32767 };
    __m128i v = _mm_min_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 8; ++i) bad |= r[i] != (a[i] < b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) int16_t r[8]; int bad = 0;
    _Alignas(16) int16_t a[8] = { 0, -1, 32767, -32768, s, s - 1, 1000, -1000 };
    _Alignas(16) int16_t b[8] = { 0, -1, 32767, -32768, s, s + 1, -1000, 1000 };
    __m128i v = _mm_min_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 8; ++i) bad |= r[i] != (a[i] < b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) int16_t r[8]; int bad = 0;
    _Alignas(16) int16_t a[8] = { s + 1, s - 2, -s * 100, s * 100, -32768 + s, 32767 - s, -s, s * 7 };
    _Alignas(16) int16_t b[8] = { s - 2, s + 1, s * 100, -s * 100, 32767 - s, -32768 + s, s * 7, -s };
    __m128i v = _mm_min_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 8; ++i) bad |= r[i] != (a[i] < b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 4
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) int16_t r[8]; int bad = 0;
    _Alignas(16) int16_t a[8] = { -s * 2, s * 4, -s * 100, s * 200, -32768 + s, 32767 - s, s - 50, 50 - s };
    _Alignas(16) int16_t b[8] = { 50 - s, s - 50, 32767 - s, -32768 + s, s * 200, -s * 100, s * 4, -s * 2 };
    __m128i v = _mm_min_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 8; ++i) bad |= r[i] != (a[i] < b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) int16_t r[8]; int bad = 0;
    _Alignas(16) int16_t a[8] = { -32768, 32767, 0, s, -32768, 32767 - s, -s, s + 1 };
    _Alignas(16) int16_t b[8] = { 32767, -32768, s, 0, -32768 + s, 32767, 0, -s - 1 };
    __m128i v = _mm_max_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 8; ++i) bad |= r[i] != (a[i] > b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) int16_t r[8]; int bad = 0;
    _Alignas(16) int16_t a[8] = { 0, 1, -1, 32767, -32768, s, s + 30, -s * 40 };
    _Alignas(16) int16_t b[8] = { 0, 1, -1, 32767, -32768, s, -s * 40, s + 30 };
    __m128i v = _mm_max_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 8; ++i) bad |= r[i] != (a[i] > b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) int16_t r[8]; int bad = 0;
    _Alignas(16) int16_t a[8] = { -s * 100, s * 100, s + 2, -s - 2, 32767 - s, -32768 + s, s * 3, -s * 3 };
    _Alignas(16) int16_t b[8] = { s * 100, -s * 100, -s - 2, s + 2, -32768 + s, 32767 - s, -s * 3, s * 3 };
    __m128i v = _mm_max_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 8; ++i) bad |= r[i] != (a[i] > b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) int16_t r[8]; int bad = 0;
    _Alignas(16) int16_t a[8] = { 32767 - s, -32768 + s, s * 7, -s * 7, 100 + s, -100 - s, s - 70, 70 - s };
    _Alignas(16) int16_t b[8] = { -32768 + s, 32767 - s, -s * 7, s * 7, -100 - s, 100 + s, 70 - s, s - 70 };
    __m128i v = _mm_max_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 8; ++i) bad |= r[i] != (a[i] > b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) uint8_t r[16]; int bad = 0;
    _Alignas(16) uint8_t a[16] = { 0, 255, 1, 254, 127, 128, s, (uint8_t)(s + 250), 0, 255, (uint8_t)(s - 10), (uint8_t)(200 + s), 100, 200, 250, s };
    _Alignas(16) uint8_t b[16] = { 255, 0, 254, 1, 128, 127, s, (uint8_t)(s - 10), s, 254, 255, (uint8_t)(100 + s), 200, 100, s, 250 };
    __m128i v = _mm_min_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 16; ++i) bad |= r[i] != (a[i] < b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) uint8_t r[16]; int bad = 0;
    _Alignas(16) uint8_t a[16] = { 0, 255, 1, 127, 128, 254, s, (uint8_t)(s + 240), (uint8_t)(s + 10), 42, 42, 99, 200, 7, 251, 64 };
    _Alignas(16) uint8_t b[16] = { 0, 255, 1, 127, 128, 254, s, (uint8_t)(s + 240), (uint8_t)(s - 15), 42, 10, 99, 7, 200, 64, 251 };
    __m128i v = _mm_min_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 16; ++i) bad |= r[i] != (a[i] < b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) uint8_t r[16]; int bad = 0;
    _Alignas(16) uint8_t a[16] = { (uint8_t)(s + 0), (uint8_t)(s + 4), (uint8_t)(s + 8), (uint8_t)(s + 12), (uint8_t)(s + 16), (uint8_t)(s + 20), (uint8_t)(s + 24), (uint8_t)(s + 28), (uint8_t)(s + 32), (uint8_t)(s + 36), (uint8_t)(s + 40), (uint8_t)(s + 44), (uint8_t)(s + 48), (uint8_t)(s + 52), (uint8_t)(s + 56), (uint8_t)(s + 60) };
    _Alignas(16) uint8_t b[16] = { (uint8_t)(s + 4), (uint8_t)(s + 0), (uint8_t)(s + 12), (uint8_t)(s + 8), (uint8_t)(s + 20), (uint8_t)(s + 16), (uint8_t)(s + 28), (uint8_t)(s + 24), (uint8_t)(s + 36), (uint8_t)(s + 32), (uint8_t)(s + 44), (uint8_t)(s + 40), (uint8_t)(s + 52), (uint8_t)(s + 48), (uint8_t)(s + 60), (uint8_t)(s + 56) };
    __m128i v = _mm_min_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 16; ++i) bad |= r[i] != (a[i] < b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) uint8_t r[16]; int bad = 0;
    _Alignas(16) uint8_t a[16] = { (uint8_t)(s - 10), (uint8_t)(250 + s), (uint8_t)(s - 20), 0, 255, (uint8_t)(s + 100), (uint8_t)(s + 150), (uint8_t)(s - 50), (uint8_t)(s * 9), (uint8_t)(s * 12), 12, 200, (uint8_t)(s + 230), (uint8_t)(s - 100), 240, 33 };
    _Alignas(16) uint8_t b[16] = { (uint8_t)(250 + s), (uint8_t)(s - 10), 0, (uint8_t)(s - 20), (uint8_t)(s + 100), 255, (uint8_t)(s - 50), (uint8_t)(s + 150), (uint8_t)(s * 12), (uint8_t)(s * 9), 200, 12, (uint8_t)(s - 100), (uint8_t)(s + 230), 33, 240 };
    __m128i v = _mm_min_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 16; ++i) bad |= r[i] != (a[i] < b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) uint8_t r[16]; int bad = 0;
    _Alignas(16) uint8_t a[16] = { 0, 255, 1, 254, s, 128, 127, (uint8_t)(s + 250), 0, (uint8_t)(s - 10), 200, 250, 42, 10, 100, 175 };
    _Alignas(16) uint8_t b[16] = { 255, 0, 254, 1, s, 127, 128, (uint8_t)(s - 10), (uint8_t)(s + 250), 0, 50, 5, 42, 200, 175, 100 };
    __m128i v = _mm_max_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 16; ++i) bad |= r[i] != (a[i] > b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) uint8_t r[16]; int bad = 0;
    _Alignas(16) uint8_t a[16] = { 0, 1, 2, 3, 4, 5, 254, 255, s, (uint8_t)(s + 250), (uint8_t)(s - 10), (uint8_t)(200 + s), 100, 101, 150, 151 };
    _Alignas(16) uint8_t b[16] = { 0, 1, 2, 3, 4, 5, 254, 255, s, (uint8_t)(s + 250), (uint8_t)(200 + s), (uint8_t)(s - 10), 101, 100, 151, 150 };
    __m128i v = _mm_max_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 16; ++i) bad |= r[i] != (a[i] > b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) uint8_t r[16]; int bad = 0;
    _Alignas(16) uint8_t a[16] = { (uint8_t)(s + 0), (uint8_t)(s + 3), (uint8_t)(s + 6), (uint8_t)(s + 9), (uint8_t)(s + 12), (uint8_t)(s + 15), (uint8_t)(s + 18), (uint8_t)(s + 21), (uint8_t)(s + 24), (uint8_t)(s + 27), (uint8_t)(s + 30), (uint8_t)(s + 33), (uint8_t)(s + 36), (uint8_t)(s + 39), (uint8_t)(s + 42), (uint8_t)(s + 45) };
    _Alignas(16) uint8_t b[16] = { (uint8_t)(s + 3), (uint8_t)(s + 0), (uint8_t)(s + 9), (uint8_t)(s + 6), (uint8_t)(s + 15), (uint8_t)(s + 12), (uint8_t)(s + 21), (uint8_t)(s + 18), (uint8_t)(s + 27), (uint8_t)(s + 24), (uint8_t)(s + 33), (uint8_t)(s + 30), (uint8_t)(s + 39), (uint8_t)(s + 36), (uint8_t)(s + 45), (uint8_t)(s + 42) };
    __m128i v = _mm_max_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 16; ++i) bad |= r[i] != (a[i] > b[i] ? a[i] : b[i]);
    return bad;
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile int seed = 5; int s = seed; _Alignas(16) uint8_t r[16]; int bad = 0;
    _Alignas(16) uint8_t a[16] = { 0, 255, (uint8_t)(s + 240), (uint8_t)(s - 10), (uint8_t)(s * 11), (uint8_t)(s * 13), 127, 128, 10, 20, (uint8_t)(s + 100), (uint8_t)(s + 150), (uint8_t)(s - 40), (uint8_t)(s - 60), 249, 6 };
    _Alignas(16) uint8_t b[16] = { 255, 0, (uint8_t)(s - 10), (uint8_t)(s + 240), (uint8_t)(s * 13), (uint8_t)(s * 11), 128, 127, (uint8_t)(s + 150), (uint8_t)(s + 100), 20, 10, 249, 6, (uint8_t)(s - 60), (uint8_t)(s - 40) };
    __m128i v = _mm_max_epu8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b));
    _mm_storeu_si128((__m128i *)r, v);
    for (int i = 0; i < 16; ++i) bad |= r[i] != (a[i] > b[i] ? a[i] : b[i]);
    return bad;
}
#else
#error "BUSTER_CASE must be 1 through 16"
#endif
