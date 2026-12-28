static inline __attribute__((always_inline)) uint64_t wf_expr_columns(__m128i operators, uint32_t count)
{
#define BUSTER_WF_LIMIT(i) ((uint8_t)(wf_op_lut32[(i)] >> 15))
#define BUSTER_WF_LIMIT8(i)                                                                                       \
    BUSTER_WF_LIMIT(i), BUSTER_WF_LIMIT(i + 1), BUSTER_WF_LIMIT(i + 2), BUSTER_WF_LIMIT(i + 3),                     \
    BUSTER_WF_LIMIT(i + 4), BUSTER_WF_LIMIT(i + 5), BUSTER_WF_LIMIT(i + 6), BUSTER_WF_LIMIT(i + 7)
    static const uint8_t limits[64] __attribute__((aligned(64))) = {
        [32] = BUSTER_WF_LIMIT8(32), BUSTER_WF_LIMIT8(40), BUSTER_WF_LIMIT8(48), BUSTER_WF_LIMIT8(56),
    };
#undef BUSTER_WF_LIMIT8
#undef BUSTER_WF_LIMIT
    const __m512i limit = _mm512_permutexvar_epi8(_mm512_zextsi128_si512(operators), _mm512_load_si512(limits));
    const __m512i index = _mm512_setr_epi64(0, 0x0101010101010101LL, 0x0202020202020202LL, 0x0303030303030303LL,
                                             0x0404040404040404LL, 0x0505050505050505LL, 0x0606060606060606LL, 0x0707070707070707LL);
    const __m512i rows = _mm512_permutexvar_epi8(index, _mm512_and_si512(limit, _mm512_set1_epi8(-2)));
    const __m512i cols = _mm512_broadcastq_epi64(_mm512_castsi512_si128(limit));
    const uint64_t upper = _bzhi_u64(UINT64_C(0x0080c0e0f0f8fcfe), count * 8u);
    const __m128i cmp = _mm_cvtsi64_si128((long long)(upper & _mm512_cmpge_epu8_mask(rows, cols)));
    const __m128i first = _mm_and_si128(cmp, _mm_sub_epi8(_mm_setzero_si128(), cmp));
    // The affine instruction transposes eight one-hot endpoint bytes.
    // Reversal within a column is immaterial to its population count.
    const __m128i bits = _mm_cvtsi64_si128((long long)UINT64_C(0x8040201008040201));
    const __m128i ends = _mm_gf2p8affine_epi64_epi8(bits, first, 0);
    return (uint64_t)_mm_cvtsi128_si64(_mm_popcnt_epi8(ends));
}
