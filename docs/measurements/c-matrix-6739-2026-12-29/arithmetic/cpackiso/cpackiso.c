// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <emmintrin.h>

int main(void)
{
#if BUSTER_CASE & 1
    _Alignas(16) volatile unsigned char v[32] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7};
#else
    _Alignas(16) volatile unsigned char v[32] = {0, 1, 2, 3, 4};
#endif
    _Alignas(16) unsigned char a[16], b[16], out[16];
    int bad = 0;
#if BUSTER_CASE & 4
    for (int i = 0; i < 16; ++i) { a[i] = v[i]; b[i] = v[16 + i]; }
#else
    for (int i = 0; i < 16; ++i) { a[i] = v[i]; b[i] = v[i + 16]; }
#endif
#if BUSTER_CASE & 2
    _mm_storeu_si128((__m128i *)out,
        _mm_unpacklo_epi8(_mm_loadu_si128((const __m128i *)a),
                          _mm_loadu_si128((const __m128i *)b)));
#else
    for (int i = 0; i < 8; ++i) { out[2*i] = a[i]; out[2*i + 1] = b[i]; }
#endif
    for (int i = 0; i < 16; ++i) {
        int e = (i & 1) ? b[i / 2] : a[i / 2];
#if BUSTER_CASE & 8
        bad |= (out[i] != e);
#else
        bad |= out[i] != e;
#endif
    }
    return bad;
}
