static inline __attribute__((always_inline)) bool wf_ifx_order(
    __m512i k, uint64_t opens, uint64_t closes, uint64_t ops, uint32_t count, uint64_t* order, uint64_t* operators)
{
    const __m512i index = _mm512_setr_epi64(
        0x0706050403020100LL, 0x0f0e0d0c0b0a0908LL, 0x1716151413121110LL, 0x1f1e1d1c1b1a1918LL,
        0x2726252423222120LL, 0x2f2e2d2c2b2a2928LL, 0x3736353433323130LL, 0x3f3e3d3c3b3a3938LL);
    const __m512i offsets = _mm512_maskz_compress_epi8(ops, index);
    const __m512i positions = _mm512_cvtepu8_epi64(_mm512_castsi512_si128(offsets));
    const __m512i ones = _mm512_set1_epi64(1);
    const __m512i prefix = _mm512_sub_epi64(_mm512_sllv_epi64(ones, positions), ones);
    const __m512i lp = _mm512_and_si512(prefix, _mm512_set1_epi64((long long)opens));
    const __m512i rp = _mm512_and_si512(prefix, _mm512_set1_epi64((long long)closes));
    const __m512i depth = _mm512_sub_epi64(_mm512_popcnt_epi64(lp), _mm512_popcnt_epi64(rp));
    const __mmask8 live = (__mmask8)((1u << count) - 1u);
    const bool ok = _mm512_mask_cmpgt_epu64_mask(live, _mm512_sub_epi64(depth, ones), _mm512_set1_epi64(14)) == 0u;
    if (ok)
    {
        const __m512i tokens = _mm512_maskz_compress_epi8(ops, k);
        const __m512i table = _mm512_maskz_loadu_epi8(_bzhi_u64(UINT64_MAX, sizeof(wf_pp_prec)), wf_pp_prec);
        const __m512i prec = _mm512_permutexvar_epi8(tokens, table);
        const __m128i nesting = _mm512_cvtepi64_epi8(_mm512_slli_epi64(depth, 4));
        const __m128i key = _mm_or_si128(nesting, _mm512_castsi512_si128(prec));
        // Upper triangular 8 x 8 compare. Each pending operator reduces
        // at the first later key at or below its own. A zero key closes.
        const __m512i selectors = _mm512_srli_epi16(_mm512_and_si512(index, _mm512_set1_epi8(56)), 3);
        const __m512i rows = _mm512_permutexvar_epi8(selectors, _mm512_zextsi128_si512(key));
        const __m512i cols = _mm512_broadcastq_epi64(key);
        const uint64_t upper = _bzhi_u64(UINT64_C(0x0080c0e0f0f8fcfe), count * 8u);
        const __m128i cmp = _mm_cvtsi64_si128((long long)(upper & _mm512_cmpge_epu8_mask(rows, cols)));
        const __m128i first = _mm_and_si128(cmp, _mm_sub_epi8(_mm_setzero_si128(), cmp));
        // GFNI transposes the one-hot endpoints and reverses the order
        // inside ties. Compression gives (right endpoint, operator) pairs.
        const __m128i bits = _mm_cvtsi64_si128((long long)UINT64_C(0x8040201008040201));
        const __m128i ends = _mm_gf2p8affine_epi64_epi8(bits, first, 0);
        const __mmask64 lanes = (__mmask64)_mm_cvtsi128_si64(ends);
        const __m512i cells = _mm512_xor_si512(index, _mm512_set1_epi8(7));
        const __m512i sorted = _mm512_maskz_compress_epi8(lanes, cells);
        *order = (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(sorted));
        *operators = (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(tokens));
    }
    return ok;
}
