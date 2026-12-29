// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <emmintrin.h>

int main(void)
{
#if BUSTER_CASE == 1 || BUSTER_CASE == 3
    _Alignas(16) volatile unsigned char v[32] = {0, 1, 2, 3, 4};
#else
    volatile unsigned char v[32] = {0, 1, 2, 3, 4};
#endif
    _Alignas(16) unsigned char a[16], b[16], out[16];
    for (int i = 0; i < 16; ++i) { a[i] = v[i]; b[i] = v[i + 16]; }
#if BUSTER_CASE <= 2
    _mm_storeu_si128((__m128i *)out,
        _mm_unpacklo_epi8(_mm_loadu_si128((const __m128i *)a),
                          _mm_loadu_si128((const __m128i *)b)));
#else
    for (int i = 0; i < 8; ++i) { out[2*i] = a[i]; out[2*i + 1] = b[i]; }
#endif
    int bad = 0;
    for (int i = 0; i < 16; ++i) {
        int e = (i & 1) ? b[i / 2] : a[i / 2];
        bad |= out[i] != e;
    }
    return bad;
}
