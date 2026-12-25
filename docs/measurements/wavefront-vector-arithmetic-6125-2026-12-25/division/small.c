// The algorithm for u64 with double (53 bits), at a small scale: uN with half precision (11 bits), every pair.
// A sum, product, quotient of two halves rounded to float and then to half is the correctly rounded one (24 >= 2 * 11 + 2).
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static inline __m512 half(__m512 x) { return _mm512_cvtph_ps(_mm512_cvtps_ph(x, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC)); }
int main(int argc, char** argv)
{
    const uint32_t n = (uint32_t)atoi(argv[1]), drop = argc > 2 ? (uint32_t)atoi(argv[2]) : 0u;
    const __m512i top = _mm512_set1_epi32((int)((1u << n) - 1u));
    const __m512 less = half(_mm512_set1_ps(drop == 1u ? 1.0f : 1.0f - 0x1p-8f)); // 1 - 2^-(p - 3)
    uint64_t wrong = 0, most = 0;
    for (uint32_t b = 1; b < 1u << n; b++)
    {
        const __m512i vb = _mm512_set1_epi32((int)b);
        const __m512 db = half(_mm512_cvtepi32_ps(vb));
        const __m512 fb = _mm512_cvtepi32_ps(vb);
        for (uint32_t a = 0; a < 1u << n; a += 16)
        {
            const __m512i va = _mm512_add_epi32(_mm512_set1_epi32((int)a), _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15));
            // a conversion that doesn't fit gives all ones, as vcvttpd2uqq does
            __m512i q0 = _mm512_min_epu32(_mm512_cvttps_epu32(half(_mm512_mul_ps(half(_mm512_div_ps(half(_mm512_cvtepi32_ps(va)), db)), less))), top);
            __m512i r0 = _mm512_and_si512(_mm512_sub_epi32(va, _mm512_mullo_epi32(q0, vb)), top);
            __m512i q1 = _mm512_min_epu32(_mm512_cvttps_epu32(half(_mm512_mul_ps(half(_mm512_div_ps(half(_mm512_cvtepi32_ps(r0)), db)), less))), top);
            if (drop == 2u) q1 = _mm512_setzero_si512();
            __m512i r1 = _mm512_and_si512(_mm512_sub_epi32(r0, _mm512_mullo_epi32(q1, vb)), top);
            __mmask16 k = _mm512_cmpge_epu32_mask(r1, vb);
            if (drop == 3u) k = 0;
            __m512i q = _mm512_and_si512(_mm512_mask_add_epi32(_mm512_add_epi32(q0, q1), k, _mm512_add_epi32(q0, q1), _mm512_set1_epi32(1)), top);
            __m512i want = _mm512_cvttps_epi32(_mm512_div_ps(_mm512_cvtepi32_ps(va), fb));
            wrong += (uint64_t)__builtin_popcount(_mm512_cmpneq_epi32_mask(q, want));
            const uint32_t left = _mm512_reduce_max_epu32(r1);
            if (left > most * b && b) most = left / b;
        }
    }
    printf("%u bits, 11-bit significand%s: %llu pairs, %llu wrong\n", n, drop == 1u ? ", without the bias" : drop == 2u ? ", one round" : drop == 3u ? ", without the last step" : "", (1ull << n) * ((1ull << n) - 1), (unsigned long long)wrong);
    return 0;
}
