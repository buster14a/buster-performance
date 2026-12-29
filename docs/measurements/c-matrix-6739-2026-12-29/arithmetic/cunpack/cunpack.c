// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <emmintrin.h>

typedef union { __m128i v; unsigned char b[16]; } Lanes;
__attribute__((noinline)) __m128i apply(__m128i a, __m128i b)
{
    return _mm_unpacklo_epi8(a, b);
}
int main(void)
{
    volatile int seed = 4;
    Lanes a, b, out;
    for (int i = 0; i < 16; ++i) {
        a.b[i] = (unsigned char)(i + seed);
        b.b[i] = (unsigned char)(101 - i);
    }
    out.v = apply(a.v, b.v);
    for (int i = 0; i < 8; ++i) {
        if (out.b[2*i] != a.b[i] || out.b[2*i + 1] != b.b[i]) return 1;
    }
    return 0;
}
