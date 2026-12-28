// Columns are incoming operators, rows are pending operators. The first
// matching later column is the point at which a pending operator reduces.
// Bit 15 of an incoming opcode adds one to the threshold for right
// associativity. The zero column following the operators closes the group.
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
    // Transpose the one-hot endpoints. GFNI reverses the order within
    // each byte, so compression visits equal endpoints in LIFO order.
    const __m128i bits = _mm_cvtsi64_si128((long long)UINT64_C(0x8040201008040201));
    const __m128i ends = _mm_gf2p8affine_epi64_epi8(bits, first, 0);
    const __m512i cells = _mm512_setr_epi64(
        0x0001020304050607LL, 0x08090a0b0c0d0e0fLL, 0x1011121314151617LL, 0x18191a1b1c1d1e1fLL,
        0x2021222324252627LL, 0x28292a2b2c2d2e2fLL, 0x3031323334353637LL, 0x38393a3b3c3d3e3fLL);
    const __mmask64 lanes = (__mmask64)_mm_cvtsi128_si64(ends);
    const __m512i order = _mm512_maskz_compress_epi8(lanes, cells);
    return (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(order));
}
