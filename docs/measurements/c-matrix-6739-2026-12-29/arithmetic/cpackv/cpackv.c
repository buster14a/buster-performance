// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <emmintrin.h>

#if BUSTER_CASE == 1  /* _mm_packs_epi16 */
int main(void)
{
    _Alignas(16) volatile signed short v[16] = {-32768, -129, -128, -127, 0, 126, 127, 128, -1, 1, -32768, 32767, -129, 128, 127, -128};
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) signed char out[16];
    int bad = 0;
    for (int i = 0; i < 8; ++i) { a[i] = v[i]; b[i] = v[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packs_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int s = i < 8 ? a[i] : b[i - 8]; int e = s < -128 ? -128 : (s > 127 ? 127 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 2  /* _mm_packs_epi16 */
int main(void)
{
    _Alignas(16) volatile signed short v[16] = {-200, -199, -150, -129, 128, 129, 200, 32767, -32768, 32767, -1, 0, 1, 127, -128, 126};
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) signed char out[16];
    int bad = 0;
    for (int i = 0; i < 8; ++i) { a[i] = v[i]; b[i] = v[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packs_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int s = i < 8 ? a[i] : b[i - 8]; int e = s < -128 ? -128 : (s > 127 ? 127 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 3  /* _mm_packs_epi16 */
int main(void)
{
    _Alignas(16) volatile signed short v[16] = {-32768, -32767, -300, -129, -2, -1, 0, 1, 128, 254, 300, 32767, 127, 126, 125, -128};
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) signed char out[16];
    int bad = 0;
    for (int i = 0; i < 8; ++i) { a[i] = v[i]; b[i] = v[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packs_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int s = i < 8 ? a[i] : b[i - 8]; int e = s < -128 ? -128 : (s > 127 ? 127 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 4  /* _mm_packs_epi16 */
int main(void)
{
    _Alignas(16) volatile signed short v[16] = {127, -128, 0, 1, -1, 64, -64, 126, -127, 128, -129, 255, -256, 32767, -32768, 125};
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) signed char out[16];
    int bad = 0;
    for (int i = 0; i < 8; ++i) { a[i] = v[i]; b[i] = v[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packs_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int s = i < 8 ? a[i] : b[i - 8]; int e = s < -128 ? -128 : (s > 127 ? 127 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 5  /* _mm_packs_epi32 */
int main(void)
{
    _Alignas(16) volatile signed int v[8] = {-32769, -32768, 32767, 32768, -2147483647 - 1, -1, 0, 2147483647};
    _Alignas(16) signed int a[4], b[4]; _Alignas(16) signed short out[8];
    int bad = 0;
    for (int i = 0; i < 4; ++i) { a[i] = v[i]; b[i] = v[4 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packs_epi32(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 8; ++i) { int s = i < 4 ? a[i] : b[i - 4]; int e = s < -32768 ? -32768 : (s > 32767 ? 32767 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 6  /* _mm_packs_epi32 */
int main(void)
{
    _Alignas(16) volatile signed int v[8] = {-100000, -32769, -32768, -32767, 32768, 100000, 32767, 32766};
    _Alignas(16) signed int a[4], b[4]; _Alignas(16) signed short out[8];
    int bad = 0;
    for (int i = 0; i < 4; ++i) { a[i] = v[i]; b[i] = v[4 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packs_epi32(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 8; ++i) { int s = i < 4 ? a[i] : b[i - 4]; int e = s < -32768 ? -32768 : (s > 32767 ? 32767 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 7  /* _mm_packs_epi32 */
int main(void)
{
    _Alignas(16) volatile signed int v[8] = {-1, 0, 1, 32767, -32768, 2147483647, -2147483647 - 1, 42};
    _Alignas(16) signed int a[4], b[4]; _Alignas(16) signed short out[8];
    int bad = 0;
    for (int i = 0; i < 4; ++i) { a[i] = v[i]; b[i] = v[4 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packs_epi32(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 8; ++i) { int s = i < 4 ? a[i] : b[i - 4]; int e = s < -32768 ? -32768 : (s > 32767 ? 32767 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 8  /* _mm_packs_epi32 */
int main(void)
{
    _Alignas(16) volatile signed int v[8] = {2147483647, 32768, -32769, -2147483647 - 1, 32767, -32768, 1, -1};
    _Alignas(16) signed int a[4], b[4]; _Alignas(16) signed short out[8];
    int bad = 0;
    for (int i = 0; i < 4; ++i) { a[i] = v[i]; b[i] = v[4 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packs_epi32(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 8; ++i) { int s = i < 4 ? a[i] : b[i - 4]; int e = s < -32768 ? -32768 : (s > 32767 ? 32767 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 9  /* _mm_packus_epi16 */
int main(void)
{
    _Alignas(16) volatile signed short v[16] = {-32768, -1, 0, 1, 254, 255, 256, 32767, -32768, 255, 256, 0, -1, 127, 128, 32767};
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) unsigned char out[16];
    int bad = 0;
    for (int i = 0; i < 8; ++i) { a[i] = v[i]; b[i] = v[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packus_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int s = i < 8 ? a[i] : b[i - 8]; int e = s < 0 ? 0 : (s > 255 ? 255 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 10  /* _mm_packus_epi16 */
int main(void)
{
    _Alignas(16) volatile signed short v[16] = {-200, -129, -128, -127, 0, 100, 255, 256, 255, 254, 1, -1, 257, 1000, 32767, -32768};
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) unsigned char out[16];
    int bad = 0;
    for (int i = 0; i < 8; ++i) { a[i] = v[i]; b[i] = v[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packus_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int s = i < 8 ? a[i] : b[i - 8]; int e = s < 0 ? 0 : (s > 255 ? 255 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 11  /* _mm_packus_epi16 */
int main(void)
{
    _Alignas(16) volatile signed short v[16] = {-32768, -300, -256, -255, 255, 256, 300, 32767, 0, 1, 2, 3, 127, 128, 254, 255};
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) unsigned char out[16];
    int bad = 0;
    for (int i = 0; i < 8; ++i) { a[i] = v[i]; b[i] = v[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packus_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int s = i < 8 ? a[i] : b[i - 8]; int e = s < 0 ? 0 : (s > 255 ? 255 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 12  /* _mm_packus_epi16 */
int main(void)
{
    _Alignas(16) volatile signed short v[16] = {255, 0, -1, 256, 32767, -32768, 128, -128, 1, 2, 3, 4, 5, 6, 7, 8};
    _Alignas(16) signed short a[8], b[8]; _Alignas(16) unsigned char out[16];
    int bad = 0;
    for (int i = 0; i < 8; ++i) { a[i] = v[i]; b[i] = v[8 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_packus_epi16(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int s = i < 8 ? a[i] : b[i - 8]; int e = s < 0 ? 0 : (s > 255 ? 255 : s); bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 13  /* _mm_unpacklo_epi8 */
int main(void)
{
    _Alignas(16) volatile unsigned char v[32] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7};
    _Alignas(16) unsigned char a[16], b[16], out[16];
    int bad = 0;
    for (int i = 0; i < 16; ++i) { a[i] = v[i]; b[i] = v[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_unpacklo_epi8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int e = (i & 1) ? b[i / 2] : a[i / 2]; bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 14  /* _mm_unpacklo_epi8 */
int main(void)
{
    _Alignas(16) volatile unsigned char v[32] = {0x00, 0x7f, 0x80, 0xff, 0x01, 0xfe, 0x55, 0xaa, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0xff, 0x80, 0x7f, 0x00, 0xaa, 0x55, 0xfe, 0x01, 0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7};
    _Alignas(16) unsigned char a[16], b[16], out[16];
    int bad = 0;
    for (int i = 0; i < 16; ++i) { a[i] = v[i]; b[i] = v[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_unpacklo_epi8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int e = (i & 1) ? b[i / 2] : a[i / 2]; bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 15  /* _mm_unpacklo_epi8 */
int main(void)
{
    _Alignas(16) volatile unsigned char v[32] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f};
    _Alignas(16) unsigned char a[16], b[16], out[16];
    int bad = 0;
    for (int i = 0; i < 16; ++i) { a[i] = v[i]; b[i] = v[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_unpacklo_epi8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int e = (i & 1) ? b[i / 2] : a[i / 2]; bad |= (out[i] != e); }
    return bad;
}
#elif BUSTER_CASE == 16  /* _mm_unpacklo_epi8 */
int main(void)
{
    _Alignas(16) volatile unsigned char v[32] = {0xff, 0x00, 0xff, 0x00, 0x7f, 0x80, 0x55, 0xaa, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0x00, 0xff, 0x00, 0xff, 0xaa, 0x55, 0x80, 0x7f, 0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7};
    _Alignas(16) unsigned char a[16], b[16], out[16];
    int bad = 0;
    for (int i = 0; i < 16; ++i) { a[i] = v[i]; b[i] = v[16 + i]; }
    _mm_storeu_si128((__m128i *)out, _mm_unpacklo_epi8(_mm_loadu_si128((const __m128i *)a), _mm_loadu_si128((const __m128i *)b)));
    for (int i = 0; i < 16; ++i) { int e = (i & 1) ? b[i / 2] : a[i / 2]; bad |= (out[i] != e); }
    return bad;
}
#else
#error "define BUSTER_CASE to an integer from 1 through 16"
#endif
