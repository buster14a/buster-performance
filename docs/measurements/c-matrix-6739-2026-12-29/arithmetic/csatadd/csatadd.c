// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <emmintrin.h>
_Static_assert(sizeof(short) == 2 && sizeof(int) == 4, "LP64 lane widths");

#if BUSTER_CASE == 1
int main(void)
{
    _Alignas(16) volatile signed char src[32] = {-128, -128, -128, -127, -1, 0, 127, 127, 64, 64, -64, -64, -100, 100, -128, 127, -128, -1, 0, -1, -128, 0, 0, 1, 63, 64, -64, -65, 50, -50, 127, -128};
    _Alignas(16) signed char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epi8(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 127) s = 127; if (s < -128) s = -128; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 2
int main(void)
{
    _Alignas(16) volatile signed char src[32] = {-128, -127, -120, -100, -64, -33, -16, -1, 0, 1, 16, 33, 64, 100, 120, 127, 1, -2, -9, -29, -65, -96, -113, -128, 100, -101, 111, 94, 63, -27, -7, 0};
    _Alignas(16) signed char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epi8(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 127) s = 127; if (s < -128) s = -128; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 3
int main(void)
{
    _Alignas(16) volatile signed char src[32] = {127, 127, 100, 90, 80, 65, 50, 20, -128, -128, -100, -90, -80, -65, -50, -20, 127, 1, 28, 40, 50, 64, 80, 110, -128, -1, -29, -40, -50, -64, -80, -110};
    _Alignas(16) signed char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epi8(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 127) s = 127; if (s < -128) s = -128; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 4
int main(void)
{
    _Alignas(16) volatile signed char src[32] = {-128, 127, -1, 1, -50, 50, -100, 100, -127, 126, 0, -128, 127, -64, 64, -3, 127, -128, -1, 1, -78, 78, -27, 27, -1, 1, -128, 100, -1, -64, 63, -125};
    _Alignas(16) signed char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epi8(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 127) s = 127; if (s < -128) s = -128; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 5
int main(void)
{
    _Alignas(16) volatile signed short src[16] = {-32768, -32768, -32768, -32767, -16384, 0, 32767, 32767, -32768, -1, 32767, -1, -16384, 0, 1, 32767};
    _Alignas(16) signed short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 32767) s = 32767; if (s < -32768) s = -32768; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 6
int main(void)
{
    _Alignas(16) volatile signed short src[16] = {-32768, 32767, -32768, 32767, -32768, 32767, -16384, 16384, 0, 0, 1, -1, 32767, -32768, -16384, 16383};
    _Alignas(16) signed short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 32767) s = 32767; if (s < -32768) s = -32768; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 7
int main(void)
{
    _Alignas(16) volatile signed short src[16] = {30000, 30001, 26000, 32767, -30000, -30001, -26000, -32768, 2767, 30000, 26000, 1, -2768, -30000, -26000, -1};
    _Alignas(16) signed short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 32767) s = 32767; if (s < -32768) s = -32768; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 8
int main(void)
{
    _Alignas(16) volatile signed short src[16] = {-32768, -32768, -1, 0, 1, 100, -100, 32767, 32767, -32768, 1, 0, -1, -150, 150, 32767};
    _Alignas(16) signed short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epi16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 32767) s = 32767; if (s < -32768) s = -32768; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 9
int main(void)
{
    _Alignas(16) volatile unsigned char src[32] = {0, 0, 1, 127, 128, 128, 200, 254, 255, 255, 255, 100, 200, 250, 10, 128, 0, 255, 255, 128, 127, 128, 100, 1, 0, 1, 255, 155, 100, 5, 245, 127};
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epu8(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 255) s = 255; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 10
int main(void)
{
    _Alignas(16) volatile unsigned char src[32] = {0, 1, 2, 10, 50, 100, 127, 128, 200, 13, 42, 99, 150, 250, 128, 64, 0, 1, 2, 10, 50, 100, 127, 128, 55, 200, 215, 156, 150, 250, 0, 191};
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epu8(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 255) s = 255; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 11
int main(void)
{
    _Alignas(16) volatile unsigned char src[32] = {255, 255, 254, 200, 199, 198, 180, 170, 160, 150, 140, 130, 129, 128, 127, 126, 255, 0, 1, 100, 100, 57, 100, 100, 100, 100, 100, 100, 100, 100, 128, 129};
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epu8(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 255) s = 255; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 12
int main(void)
{
    _Alignas(16) volatile unsigned char src[32] = {0, 255, 0, 255, 1, 254, 127, 128, 64, 192, 100, 155, 200, 55, 250, 5, 255, 0, 255, 1, 254, 1, 128, 127, 192, 64, 156, 100, 56, 200, 5, 250};
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = src[i]; b[i] = src[16 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epu8(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 16; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 255) s = 255; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 13
int main(void)
{
    _Alignas(16) volatile unsigned short src[16] = {0, 0, 1, 32767, 32768, 32768, 65535, 65535, 0, 65535, 65535, 32768, 32767, 32768, 0, 1};
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epu16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 65535) s = 65535; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 14
int main(void)
{
    _Alignas(16) volatile unsigned short src[16] = {0, 1, 255, 256, 1000, 32767, 40000, 65534, 0, 1, 65535, 65279, 64535, 32768, 25535, 1};
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epu16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 65535) s = 65535; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 15
int main(void)
{
    _Alignas(16) volatile unsigned short src[16] = {65535, 65534, 60000, 50000, 40000, 32769, 32768, 65535, 65535, 1, 6000, 20000, 30000, 32767, 32767, 100};
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epu16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 65535) s = 65535; bad |= ((int)out[i] != s); }
    return bad;
}
#elif BUSTER_CASE == 16
int main(void)
{
    _Alignas(16) volatile unsigned short src[16] = {0, 1, 1000, 32767, 32768, 65535, 12345, 65500, 0, 1, 2000, 1, 32768, 1, 50000, 36};
    _Alignas(16) unsigned short a[8], b[8], out[8];
    for (int i = 0; i < 8; ++i) { a[i] = src[i]; b[i] = src[8 + i]; }
    _mm_storeu_si128((__m128i *)(void *)out, _mm_adds_epu16(_mm_loadu_si128((const __m128i *)(const void *)a), _mm_loadu_si128((const __m128i *)(const void *)b)));
    int bad = 0;
    for (int i = 0; i < 8; ++i) { int s = (int)a[i] + (int)b[i]; if (s > 65535) s = 65535; bad |= ((int)out[i] != s); }
    return bad;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
