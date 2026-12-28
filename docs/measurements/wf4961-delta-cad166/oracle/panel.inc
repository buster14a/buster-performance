static const uint8_t wf_iota64[64] __attribute__((aligned(64))) = {
    0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
    48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
};
// every other name byte by at least two. Negative bytes never clear it.
static inline __attribute__((always_inline)) __m512i wf_name_bound(__m512i v)
{
    static const int8_t bound[64] __attribute__((aligned(64))) = {
        127,  63,  63,  63,  63,  63,  63,  63,
         63,  63,  63,  63,  63,  63,  63,  63,
         63,  63,  63,  63,  63,  63,  63,  63,
         63,  63,  63, 127, 127, 127, 127,  63,
        127,  63,  63,  63,   0,  63,  63,  63,
         63,  63,  63,  63,  63,  63,  63,  63,
         47,  48,  49,  50,  51,  52,  53,  54,
         55,  56,  63, 127, 127, 127, 127, 127,
    };
    return _mm512_permutexvar_epi8(v, _mm512_load_si512(bound));
}

static inline __attribute__((always_inline)) __mmask64 wf_name_mask(__m512i v)
{
    return _mm512_cmpgt_epi8_mask(v, wf_name_bound(v));
}

static inline __attribute__((always_inline)) __mmask64 wf_name_start_mask(__m512i v)
{
    return _mm512_cmpgt_epi8_mask(_mm512_subs_epi8(v, _mm512_set1_epi8(1)), wf_name_bound(v));
}
static inline __attribute__((always_inline)) uint64_t wf_t1_hash24_ymm(__m256i vk)
{
    const __m128i lo = _mm256_castsi256_si128(vk);
    const __m128i hi = _mm256_extracti128_si256(vk, 1);
    const __m128i seed = _mm_set_epi64x((long long)UINT64_C(0x94d049bb133111eb), (long long)UINT64_C(0x9e3779b97f4a7c15));
    // Fold hi (bytes 16..23) into lo BEFORE Round 1 so every byte of 17..24B identifiers gets full
    // 2-round AES diffusion into the low 32-bit bucket index (with hi also as Round 1 key preventing cancellation).
    const __m128i h1 = _mm_aesenc_si128(_mm_add_epi64(lo, hi), hi);
    const __m128i h2 = _mm_aesenc_si128(h1, seed);
    return (uint64_t)_mm_cvtsi128_si64(h2);
}
static inline __attribute__((always_inline)) uint32_t wf_t1s_hash8(uint64_t k)
{
    return (uint32_t)((k * UINT64_C(0x9e3779b97f4a7c15)) >> 32);
}
static inline __attribute__((always_inline)) uint32_t wf_def_columns(
    const uint8_t* src, uint32_t base, uint64_t* hashes, uint32_t* offsets, uint32_t* values,
    uint32_t* meta, uint64_t* next)
{
    _Static_assert(BUSTER_WF_DEF_BATCH_MAX == 8u, "eight definitions per column");
    const uint8_t* const p = src + base;
    const __m512i ord = _mm512_load_si512((const void*)wf_iota64);
    uint64_t ends = 0u;
#pragma clang loop unroll(full)
    for (int j = 192; j >= 0; j -= 64)
    {
        const __m512i v = _mm512_loadu_si512(p + j);
        const uint64_t m = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('\n'));
        const __m512i vi = _mm512_add_epi8(ord, _mm512_set1_epi8((char)j));
        const __m512i packed = _mm512_maskz_compress_epi8((__mmask64)m, vi);
        const uint32_t shift = (uint32_t)__builtin_popcountll(m) * 8u;
        const uint64_t rest = shift < 64u ? ends << shift : 0u;
        ends = (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(packed)) | rest;
    }

    const __m256i one = _mm256_set1_epi32(1);
    const __m256i right = _mm256_cvtepu8_epi32(_mm_cvtsi64_si128((long long)ends));
    const __m256i prev = _mm256_cvtepu8_epi32(_mm_cvtsi64_si128((long long)(ends << 8)));
    const __m256i left = _mm256_mask_add_epi32(prev, (__mmask8)0xfe, prev, one);
    const __m256i q = _mm256_add_epi32(left, _mm256_set1_epi32(8));
    const __m512i begin = _mm512_i32gather_epi64(left, p, 1);
    const __mmask8 prefix = _mm512_cmpeq_epi64_mask(begin, _mm512_set1_epi64(0x20656e6966656423LL)) |
                            _mm512_cmpeq_epi64_mask(begin, _mm512_set1_epi64(0x09656e6966656423LL));
    const __m512i a = _mm512_i32gather_epi64(q, p, 1);
    const __m512i b = _mm512_i32gather_epi64(q, p + 8u, 1);
    const __m512i c = _mm512_i32gather_epi64(q, p + 16u, 1);
    const __m256i ma = _mm256_cvtepu8_epi32(_mm_cvtsi64_si128((long long)wf_name_mask(a)));
    const __m256i mb = _mm256_cvtepu8_epi32(_mm_cvtsi64_si128((long long)wf_name_mask(b)));
    const __m256i mc = _mm256_cvtepu8_epi32(_mm_cvtsi64_si128((long long)wf_name_mask(c)));
    const __m256i names = _mm256_ternarylogic_epi32(ma, _mm256_slli_epi32(mb, 8), _mm256_slli_epi32(mc, 16), 0xfe);
    const __m256i low = _mm256_andnot_si256(_mm256_add_epi32(names, one), names);
    const __m256i len = _mm256_popcnt_epi32(low);
    const __m256i split = _mm256_add_epi32(q, len);
    const __m512i tail = _mm512_i32gather_epi64(split, p, 1);
    const __m256i n = _mm256_sub_epi32(right, _mm256_add_epi32(split, one));
    const __mmask8 first = (__mmask8)_pext_u64(wf_name_start_mask(a), UINT64_C(0x0101010101010101));
    const __m512i sep = _mm512_and_si512(tail, _mm512_set1_epi64(255));
    const __mmask8 space = _mm512_cmpeq_epi64_mask(sep, _mm512_set1_epi64(' ')) |
                           _mm512_cmpeq_epi64_mask(sep, _mm512_set1_epi64('\t'));
    const __mmask8 empty = _mm256_cmpeq_epi32_mask(n, _mm256_set1_epi32(-1)) |
                           (space & _mm256_cmpeq_epi32_mask(n, _mm256_setzero_si256()));

    // Right-justify the digits and give the unused bytes value zero.
    const __m512i rhs = _mm512_srli_epi64(tail, 8);
    const __m512i shift = _mm512_cvtepu32_epi64(_mm256_slli_epi32(_mm256_sub_epi32(_mm256_set1_epi32(8), n), 3));
    const __m512i digits = _mm512_sllv_epi64(_mm512_sub_epi8(rhs, _mm512_set1_epi8('0')), shift);
    const __m512i excess = _mm512_subs_epu8(digits, _mm512_set1_epi8(9));
    const __mmask8 lead = _mm512_cmpeq_epi64_mask(_mm512_and_si512(rhs, _mm512_set1_epi64(255)), _mm512_set1_epi64('0'));
    const __mmask8 valid = _mm512_cmpeq_epi64_mask(excess, _mm512_setzero_si512()) &
                           ~(lead & _mm256_cmpgt_epi32_mask(n, one));
    const __mmask8 short_rhs = _mm256_cmplt_epu32_mask(_mm256_sub_epi32(n, one), _mm256_set1_epi32(7));
    // A single short name (strictly shorter than __LINE__) or a
    // multi-byte number starting with zero keeps its original spelling.
    const __mmask8 named = (__mmask8)_pext_u64(wf_name_start_mask(rhs), UINT64_C(0x0101010101010101));
    const __m256i word = _mm256_cvtepu8_epi32(_mm_cvtsi64_si128((long long)wf_name_mask(rhs)));
    const __m256i initial = _mm256_andnot_si256(_mm256_add_epi32(word, one), word);
    const __mmask8 whole = _mm256_cmpeq_epi32_mask(n, _mm256_popcnt_epi32(initial));
    const __mmask8 lazy = short_rhs & whole & (named | (lead & _mm256_cmpgt_epi32_mask(n, one)));
    const uint32_t ok = prefix & first & (empty | (space & ((short_rhs & valid) | lazy)));
    const uint32_t count = (uint32_t)_tzcnt_u32(~ok);
    if (count != 0u)
    {
        const __m512i pairs = _mm512_maddubs_epi16(digits, _mm512_set1_epi16(0x010a));
        const __m512i quads = _mm512_madd_epi16(pairs, _mm512_set1_epi32(0x00010064));
        const __m512i all = _mm512_add_epi32(_mm512_mullo_epi32(quads, _mm512_set1_epi32(10000)),
                                             _mm512_srli_epi64(quads, 32));
        const __m256i kinds = _mm256_mask_add_epi32(len, (__mmask8)~empty, len,
                                                     _mm256_set1_epi32(BUSTER_WF_DEF_KIND_INT << 8));
        const __m256i extent = _mm256_slli_epi32(_mm256_add_epi32(n, _mm256_set1_epi32(2)), 16);
        const __m256i tag = _mm256_or_si256(len, _mm256_set1_epi32(BUSTER_WF_DEF_KIND_LAZY << 8));
        const __m256i pos = _mm256_set1_epi32((int)base);
        const __m256i value = _mm256_mask_add_epi32(_mm512_cvtepi64_epi32(all), lazy, split, pos);
        _mm256_storeu_si256((__m256i*)offsets, _mm256_add_epi32(q, pos));
        _mm256_storeu_si256((__m256i*)values, value);
        _mm256_storeu_si256((__m256i*)meta, _mm256_mask_or_epi32(kinds, lazy, extent, tag));

        // Form the same two independent name hash widths as the regular
        // interner. Each 128-bit lane carries one original byte string.
        const __mmask64 ka = (__mmask64)_mm_cvtsi128_si64(_mm256_cvtepi32_epi8(low));
        const __mmask64 kb = (__mmask64)_mm_cvtsi128_si64(_mm256_cvtepi32_epi8(_mm256_srli_epi32(low, 8)));
        const __mmask64 kc = (__mmask64)_mm_cvtsi128_si64(_mm256_cvtepi32_epi8(_mm256_srli_epi32(low, 16)));
        const __m512i va = _mm512_maskz_mov_epi8(ka, a);
        const __m512i vb = _mm512_maskz_mov_epi8(kb, b);
        const __m512i vc = _mm512_maskz_mov_epi8(kc, c);
        const __m512i lo0 = _mm512_unpacklo_epi64(va, vb);
        const __m512i lo1 = _mm512_unpackhi_epi64(va, vb);
        const __m512i hi0 = _mm512_unpacklo_epi64(vc, _mm512_setzero_si512());
        const __m512i hi1 = _mm512_unpackhi_epi64(vc, _mm512_setzero_si512());
        const __m128i seed = _mm_set_epi64x((long long)UINT64_C(0x94d049bb133111eb), (long long)UINT64_C(0x9e3779b97f4a7c15));
        const __m512i h0 = _mm512_aesenc_epi128(_mm512_add_epi64(lo0, hi0), hi0);
        const __m512i h1 = _mm512_aesenc_epi128(_mm512_add_epi64(lo1, hi1), hi1);
        const __m512i even = _mm512_aesenc_epi128(h0, _mm512_broadcast_i64x2(seed));
        const __m512i odd = _mm512_aesenc_epi128(h1, _mm512_broadcast_i64x2(seed));
        const __m512i med = _mm512_unpacklo_epi64(even, odd);
        const __m512i mul = _mm512_mullo_epi64(va, _mm512_set1_epi64((long long)UINT64_C(0x9e3779b97f4a7c15)));
        const __mmask8 small = _mm256_cmple_epu32_mask(len, _mm256_set1_epi32(8));
        _mm512_storeu_si512(hashes, _mm512_mask_blend_epi64(small, med, _mm512_srli_epi64(mul, 32)));
        *next = (uint64_t)base + (uint8_t)(ends >> ((count - 1u) * 8u)) + 1u;
    }
    return count;
}
