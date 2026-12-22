// Hand-scheduled forms: what a programmer writes who counts ports and latencies. Compiled with clang -O3. The matrix product is
// buster's hand_matmul_f32 (tests/wavefront/opt_bench/track2_hand.c), built beside this file.
#include "s0.h"

// Two vectors a turn; the second's place is the first's plus its count.
S0_KERNEL size_t hand_filter(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t)
{
    const __m512i vt = _mm512_set1_epi32((int)t);
    size_t at = 0;
    size_t i = 0;
    for (; i + 32 <= n; i += 32)
    {
        const __m512i x0 = _mm512_loadu_si512(in + i);
        const __m512i x1 = _mm512_loadu_si512(in + i + 16);
        const __mmask16 m0 = _mm512_cmplt_epu32_mask(x0, vt);
        const __mmask16 m1 = _mm512_cmplt_epu32_mask(x1, vt);
        const uint32_t c0 = (uint32_t)_mm_popcnt_u32(m0);
        const uint32_t c1 = (uint32_t)_mm_popcnt_u32(m1);
        _mm512_mask_storeu_epi32(out + at, (__mmask16)_bzhi_u32(0xFFFFu, c0), _mm512_maskz_compress_epi32(m0, x0));
        _mm512_mask_storeu_epi32(out + at + c0, (__mmask16)_bzhi_u32(0xFFFFu, c1), _mm512_maskz_compress_epi32(m1, x1));
        at += (size_t)c0 + c1;
    }
    for (; i < n; i += 16)
    {
        const __mmask16 k = (__mmask16)_bzhi_u32(0xFFFFu, (uint32_t)(n - i < 16u ? n - i : 16u));
        const __m512i x = _mm512_maskz_loadu_epi32(k, in + i);
        const __mmask16 m = _mm512_mask_cmplt_epu32_mask(k, x, vt);
        const uint32_t c = (uint32_t)_mm_popcnt_u32(m);
        _mm512_mask_storeu_epi32(out + at, (__mmask16)_bzhi_u32(0xFFFFu, c), _mm512_maskz_compress_epi32(m, x));
        at += c;
    }
    return at;
}

S0_INLINE __m512i lut256(__m512i x, __m512i t0, __m512i t1, __m512i t2, __m512i t3)
{
#ifdef __AVX512VBMI__
    return _mm512_mask_blend_epi8(_mm512_movepi8_mask(x), _mm512_permutex2var_epi8(t0, x, t1), _mm512_permutex2var_epi8(t2, x, t3));
#else
    // Pairs of table bytes by vpermi2w, whose index reads bits 0 to 5 alone: the shifted index needs no mask.
    const __m512i even = _mm512_srli_epi16(_mm512_slli_epi16(x, 8), 9);
    const __m512i odd = _mm512_srli_epi16(x, 9);
    const __mmask64 top = _mm512_movepi8_mask(x);
    const __mmask32 top_even = (__mmask32)_pext_u64(top, UINT64_C(0x5555555555555555));
    const __mmask32 top_odd = (__mmask32)_mm512_movepi16_mask(x);
    const __m512i pe = _mm512_mask_blend_epi16(top_even, _mm512_permutex2var_epi16(t0, even, t1), _mm512_permutex2var_epi16(t2, even, t3));
    const __m512i po = _mm512_mask_blend_epi16(top_odd, _mm512_permutex2var_epi16(t0, odd, t1), _mm512_permutex2var_epi16(t2, odd, t3));
    // The byte of each pair that bit 0 names: a byte shuffle in place of a shift by a count for each lane.
    const __m512i bit = _mm512_and_si512(x, _mm512_set1_epi8(1));
    const __m512i step = _mm512_broadcast_i32x4(_mm_setr_epi8(0, 0, 2, 2, 4, 4, 6, 6, 8, 8, 10, 10, 12, 12, 14, 14));
    const __m512i at = _mm512_add_epi8(step, bit);
    return _mm512_mask_blend_epi8(UINT64_C(0xAAAAAAAAAAAAAAAA), _mm512_shuffle_epi8(pe, at), _mm512_shuffle_epi8(po, at));
#endif
}

S0_KERNEL void hand_classify(uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n)
{
    const __m512i t0 = _mm512_loadu_si512(table);
    const __m512i t1 = _mm512_loadu_si512(table + 64);
    const __m512i t2 = _mm512_loadu_si512(table + 128);
    const __m512i t3 = _mm512_loadu_si512(table + 192);
    size_t i = 0;
    for (; i + 256 <= n; i += 256)
    {
        _mm512_storeu_si512(out + i, lut256(_mm512_loadu_si512(in + i), t0, t1, t2, t3));
        _mm512_storeu_si512(out + i + 64, lut256(_mm512_loadu_si512(in + i + 64), t0, t1, t2, t3));
        _mm512_storeu_si512(out + i + 128, lut256(_mm512_loadu_si512(in + i + 128), t0, t1, t2, t3));
        _mm512_storeu_si512(out + i + 192, lut256(_mm512_loadu_si512(in + i + 192), t0, t1, t2, t3));
    }
    for (; i < n; i += 64)
    {
        const __mmask64 k = _bzhi_u64(UINT64_MAX, (uint32_t)(n - i < 64u ? n - i : 64u));
        _mm512_mask_storeu_epi8(out + i, k, lut256(_mm512_maskz_loadu_epi8(k, in + i), t0, t1, t2, t3));
    }
}

// Four vectors at once, tested for an early end every fourth iteration. The square of zi is made once, and a lane's count is
// taken from its mask by a subtraction.
S0_KERNEL void hand_escape(const float* restrict cx, const float* restrict cy, uint32_t* restrict out, size_t n)
{
    const __m512 four = _mm512_set1_ps(4.0f);
    const __m512i one = _mm512_set1_epi32(1);
    for (size_t i = 0; i < n; i += 64)
    {
        const uint64_t bits = _bzhi_u64(UINT64_MAX, (uint32_t)(n - i < 64u ? n - i : 64u));
        __m512 cr[4];
        __m512 ci[4];
        __m512 zr[4];
        __m512 zi[4];
        __m512i count[4];
        __mmask16 live[4];
#define EACH(r) _Pragma("clang loop unroll(full)") for (uint32_t r = 0; r < 4; r += 1)
        EACH(r)
        {
            live[r] = (__mmask16)(bits >> (16u * r));
            cr[r] = _mm512_maskz_loadu_ps(live[r], cx + i + 16u * r);
            ci[r] = _mm512_maskz_loadu_ps(live[r], cy + i + 16u * r);
            zr[r] = cr[r];
            zi[r] = ci[r];
            count[r] = _mm512_setzero_si512();
        }
        for (uint32_t t = 0; t < S0_LIMIT; t += 4)
        {
            EACH(q)
            {
                EACH(r)
                {
                    const __m512 i2 = _mm512_mul_ps(zi[r], zi[r]);
                    const __m512 mag = _mm512_fmadd_ps(zr[r], zr[r], i2);
                    live[r] = _mm512_mask_cmp_ps_mask(live[r], mag, four, _CMP_NGT_UQ);
                    count[r] = _mm512_mask_add_epi32(count[r], live[r], count[r], one);
                    const __m512 nr = _mm512_fmsub_ps(zr[r], zr[r], i2);
                    const __m512 ni = _mm512_mul_ps(_mm512_add_ps(zr[r], zr[r]), zi[r]);
                    zr[r] = _mm512_add_ps(cr[r], nr);
                    zi[r] = _mm512_add_ps(ci[r], ni);
                }
            }
            if (_kortestz_mask16_u8(_kor_mask16(live[0], live[1]), _kor_mask16(live[2], live[3])) != 0)
            {
                break;
            }
        }
        EACH(r)
        {
            _mm512_mask_storeu_epi32(out + i + 16u * r, (__mmask16)(bits >> (16u * r)), count[r]);
        }
#undef EACH
    }
}
