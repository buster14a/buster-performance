#!/usr/bin/env python3
"""Round 2 Phase C T1L A/B candidates on benchpress: branch-free Zen 5 optimizations
(zero MRU mispredicts, zero ZMM spills) vs stock and v0_oob_fix."""
import os
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_ab_5322 import (
    PP_ZMM56_OLD,
    PP_ZMM56_1WAY,
    OLD_BATCH_T1L,
    OLD_TILE_CALL,
    NEW_TILE_CALL_WHOLE,
    apply_2way_infra,
    replace_once,
)

# r1: Stock 2-loop + ONLY Loop 3 same-batch duplicate miss re-probe (isolates L3 dedup alone!)
R1_L3_REPROBE = """// Dedicated 512-bit ZMM Tier-1L batch interner for >24B identifiers (zero T1 pollution!).
BUSTER_WF_WARM_FE
static void wf_intern_batch_t1l(WfEngine* eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t nm)
{
    WfTile* const restrict tile = eng->tile;
    uint8_t* const restrict kinds = tile->kind + seg_base;
    const uint8_t* const restrict lens = tile->tok_len + seg_base;
    uint32_t* const restrict datas = tile->data + seg_base;
    const uint8_t* const restrict src = eng->src;
    WfT1LongEntry* const restrict t1l = eng->t1_long;
    const uint32_t t1l_mask = eng->t1l_mask;
    const uint64_t gen_hi = (uint64_t)eng->t1_gen << 48;
    const __m512i vmask56_gen = _mm512_setr_epi64(
        -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    const __m512i vgen512 = _mm512_set1_epi64((long long)gen_hi);
    const __m512i vmiss_key = _mm512_set1_epi8(1);

    __m512i* const restrict m_key512 = (__m512i*)tile->intern_m_key;
    uint32_t* const restrict m_off = tile->intern_batch_off;
    uint32_t* const restrict m_hash = tile->intern_l2_hash;
    uint8_t* const restrict l2_j = tile->intern_l2_j;

    for (uint32_t j = 0u; j < nm; j += 1u)
    {
        const uint32_t idx = idxs[j];
        const uint32_t l = lens[idx];
        const uint32_t o = datas[idx];
        m_off[j] = o;
        if (__builtin_expect(l <= 56u, 1))
        {
            const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
            const uint32_t h = wf_t1l_hash_zmm(vk);
            __builtin_prefetch(t1l + (h & t1l_mask), 0, 3);
            _mm512_store_si512((void*)(m_key512 + j), _mm512_mask_blend_epi64((__mmask8)0x80, vk, vgen512));
            m_hash[j] = h;
        }
        else
        {
            const uint32_t h = wf_hash_long(src + o, l);
            __builtin_prefetch(eng->l2_idents + (h & BUSTER_WF_L2_MASK), 1, 3);
            _mm512_store_si512((void*)(m_key512 + j), vmiss_key);
            m_hash[j] = h;
        }
    }

    uint32_t nl2 = 0u;
    for (uint32_t j = 0u; j < nm; j += 1u)
    {
        const uint32_t idx = idxs[j];
        const WfT1LongEntry* const el = t1l + (m_hash[j] & t1l_mask);
        const __m512i ve = _mm512_load_si512((const void*)el);
        const __m512i vk = _mm512_load_si512((const void*)(m_key512 + j));
        datas[idx] = el->data;
        kinds[idx] = el->kind;
        const uint32_t miss = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk), vmask56_gen) != 0);
        l2_j[nl2] = (uint8_t)j;
        nl2 += miss;
    }

    eng->stats.l1_hits += (nm - nl2);

    if (nl2 != 0u)
    {
        for (uint32_t q = 0u; q < nl2 && q < 16u; q += 1u)
        {
            __builtin_prefetch(eng->l2_idents + (m_hash[l2_j[q]] & BUSTER_WF_L2_MASK), 1, 3);
        }
        for (uint32_t q = 0u; q < nl2; q += 1u)
        {
            if (q + 16u < nl2)
            {
                __builtin_prefetch(eng->l2_idents + (m_hash[l2_j[q + 16u]] & BUSTER_WF_L2_MASK), 1, 3);
            }
            const uint32_t jq = l2_j[q];
            const uint32_t idx = idxs[jq];
            const uint32_t l = lens[idx];
            const uint32_t h = m_hash[jq];
            WfT1LongEntry* const el = t1l + (h & t1l_mask);
            const __m512i vk = _mm512_load_si512((const void*)(m_key512 + jq));
            if (q != 0u && __builtin_expect(l <= 56u, 1) &&
                _mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el), vk), vmask56_gen) == 0)
            {
                datas[idx] = el->data;
                kinds[idx] = el->kind;
            }
            else
            {
                const uint64_t dk = wf_intern_l2(eng, src + m_off[jq], l, h, 1u);
                const uint32_t d = (uint32_t)dk;
                const uint8_t kd = (uint8_t)(dk >> 32);
                datas[idx] = d;
                kinds[idx] = kd;
                if (__builtin_expect(wf_id_needs_dyn_line(eng, d, kd), 0))
                {
                    wf_tile_record_dyn_line_cold(eng, seg_base + idx, m_off[jq]);
                }
                else if (__builtin_expect(l <= 56u, 1))
                {
                    const uint8_t sk = wf_t1_store_kind(eng, d, kd);
                    const uint64_t dk_g = (uint64_t)d | ((uint64_t)sk << 32) | gen_hi;
                    const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)dk_g));
                    _mm512_store_si512((void*)el, entry);
                }
            }
        }
    }
}"""


# Helper: 4-wide VAESENC T1L hash for 4 keys vk0..vk3 -> 4 identical wf_t1l_hash_zmm hashes in __m128i!
# Exact mathematical identity to 4x wf_t1l_hash_zmm(vk)!
VAES_4WIDE_HELPER = """static inline __attribute__((always_inline)) __m128i wf_t1l_hash4_zmm(
    __m512i v0, __m512i v1, __m512i v2, __m512i v3, __m512i k1, __m512i k1_128_bcast, __m512i vidx048c)
{
    const __m512i r0 = _mm512_aesenc_epi128(_mm512_xor_si512(v0, k1), k1);
    const __m512i r1 = _mm512_aesenc_epi128(_mm512_xor_si512(v1, k1), k1);
    const __m512i r2 = _mm512_aesenc_epi128(_mm512_xor_si512(v2, k1), k1);
    const __m512i r3 = _mm512_aesenc_epi128(_mm512_xor_si512(v3, k1), k1);
    const __m256i y0 = _mm256_xor_si256(_mm512_castsi512_si256(r0), _mm512_extracti64x4_epi64(r0, 1));
    const __m256i y1 = _mm256_xor_si256(_mm512_castsi512_si256(r1), _mm512_extracti64x4_epi64(r1, 1));
    const __m256i y2 = _mm256_xor_si256(_mm512_castsi512_si256(r2), _mm512_extracti64x4_epi64(r2, 1));
    const __m256i y3 = _mm256_xor_si256(_mm512_castsi512_si256(r3), _mm512_extracti64x4_epi64(r3, 1));
    const __m128i x0 = _mm_xor_si128(_mm256_castsi256_si128(y0), _mm256_extracti128_si256(y0, 1));
    const __m128i x1 = _mm_xor_si128(_mm256_castsi256_si128(y1), _mm256_extracti128_si256(y1, 1));
    const __m128i x2 = _mm_xor_si128(_mm256_castsi256_si128(y2), _mm256_extracti128_si256(y2, 1));
    const __m128i x3 = _mm_xor_si128(_mm256_castsi256_si128(y3), _mm256_extracti128_si256(y3, 1));
    const __m512i z01 = _mm512_inserti32x4(_mm512_castsi128_si512(x0), x1, 1);
    const __m512i z012 = _mm512_inserti32x4(z01, x2, 2);
    const __m512i zm = _mm512_inserti32x4(z012, x3, 3);
    const __m512i h2 = _mm512_aesenc_epi128(zm, k1_128_bcast);
    const __m128i h4 = _mm512_castsi512_si128(_mm512_permutexvar_epi32(vidx048c, h2));
    return _mm_or_si128(h4, _mm_set1_epi32((int)0x80000000u));
}
"""


def make_4wide_variant(mini, use_mkey, is_2way):
    """4-wide AVX-512 Loop 1 + branch-free Loop 2 + out-of-line Loop 3 with same-batch re-probe."""
    boff_shift = 7 if is_2way else 6
    if not is_2way:
        miss_resolve = f"""BUSTER_WF_WARM_FE
static __attribute__((noinline)) void wf_intern_t1l_resolve_cold(
    WfEngine* restrict eng, uint32_t seg_base, const uint16_t* restrict idxs,
    const __m512i* restrict m_key512, const uint32_t* restrict m_off, const uint32_t* restrict m_hash,
    const uint8_t* restrict l2_j, uint32_t nl2)
{{
    WfTile* const restrict tile = eng->tile;
    uint8_t* const restrict kinds = tile->kind + seg_base;
    const uint8_t* const restrict lens = tile->tok_len + seg_base;
    uint32_t* const restrict datas = tile->data + seg_base;
    const uint8_t* const restrict src = eng->src;
    WfT1LongEntry* const restrict t1l = eng->t1_long;
    const uint32_t t1l_mask = eng->t1l_mask;
    const uint64_t gen_hi = (uint64_t)eng->t1_gen << 48;
    const __m512i vmask56_gen = _mm512_setr_epi64(
        -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    const __m512i vgen512 = _mm512_set1_epi64((long long)gen_hi);
    (void)m_key512;
    (void)vgen512;
    for (uint32_t q = 0u; q < nl2 && q < 16u; q += 1u)
    {{
        __builtin_prefetch(eng->l2_idents + (m_hash[l2_j[q]] & BUSTER_WF_L2_MASK), 1, 3);
    }}
    for (uint32_t q = 0u; q < nl2; q += 1u)
    {{
        if (q + 16u < nl2)
        {{
            __builtin_prefetch(eng->l2_idents + (m_hash[l2_j[q + 16u]] & BUSTER_WF_L2_MASK), 1, 3);
        }}
        const uint32_t jq = l2_j[q];
        const uint32_t idx = idxs[jq];
        const uint32_t l = lens[idx];
        const uint32_t o = m_off[jq];
        const uint32_t h = m_hash[jq];
        WfT1LongEntry* const el = t1l + (h & t1l_mask);
        const __m512i vk = {"_mm512_load_si512((const void*)(m_key512 + jq))" if use_mkey else "(__builtin_expect(l <= 56u, 1) ? _mm512_mask_blend_epi64((__mmask8)0x80, _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o))), vgen512) : _mm512_set1_epi8(1))"};
        if (q != 0u && __builtin_expect(l <= 56u, 1) &&
            _mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el), vk), vmask56_gen) == 0)
        {{
            datas[idx] = el->data;
            kinds[idx] = el->kind;
        }}
        else
        {{
            const uint64_t dk = wf_intern_l2(eng, src + o, l, h, 1u);
            const uint32_t d = (uint32_t)dk;
            const uint8_t kd = (uint8_t)(dk >> 32);
            datas[idx] = d;
            kinds[idx] = kd;
            if (__builtin_expect(wf_id_needs_dyn_line(eng, d, kd), 0))
            {{
                wf_tile_record_dyn_line_cold(eng, seg_base + idx, o);
            }}
            else if (__builtin_expect(l <= 56u, 1))
            {{
                const uint8_t sk = wf_t1_store_kind(eng, d, kd);
                const uint64_t dk_g = (uint64_t)d | ((uint64_t)sk << 32) | gen_hi;
                const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)dk_g));
                _mm512_store_si512((void*)el, entry);
            }}
        }}
    }}
}}"""
    else:
        miss_resolve = f"""BUSTER_WF_WARM_FE
static __attribute__((noinline)) void wf_intern_t1l_resolve_cold(
    WfEngine* restrict eng, uint32_t seg_base, const uint16_t* restrict idxs,
    const __m512i* restrict m_key512, const uint32_t* restrict m_off, const uint32_t* restrict m_hash,
    const uint8_t* restrict l2_j, uint32_t nl2)
{{
    WfTile* const restrict tile = eng->tile;
    uint8_t* const restrict kinds = tile->kind + seg_base;
    const uint8_t* const restrict lens = tile->tok_len + seg_base;
    uint32_t* const restrict datas = tile->data + seg_base;
    const uint8_t* const restrict src = eng->src;
    WfT1LongEntry* const restrict t1l = eng->t1_long;
    const uint32_t t1l_mask = eng->t1l_mask;
    const uint64_t gen_hi = (uint64_t)eng->t1_gen << 48;
    const __m512i vmask56_gen = _mm512_setr_epi64(
        -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    for (uint32_t q = 0u; q < nl2 && q < 16u; q += 1u)
    {{
        __builtin_prefetch(eng->l2_idents + (m_hash[l2_j[q]] & BUSTER_WF_L2_MASK), 1, 3);
    }}
    for (uint32_t q = 0u; q < nl2; q += 1u)
    {{
        if (q + 16u < nl2)
        {{
            __builtin_prefetch(eng->l2_idents + (m_hash[l2_j[q + 16u]] & BUSTER_WF_L2_MASK), 1, 3);
        }}
        const uint32_t jq = l2_j[q];
        const uint32_t idx = idxs[jq];
        const uint32_t l = lens[idx];
        const uint32_t o = m_off[jq];
        const uint32_t h = m_hash[jq];
        WfT1LongEntry* const el0 = t1l + ((h & t1l_mask) << 1);
        const __m512i vk = _mm512_load_si512((const void*)(m_key512 + jq));
        if (q != 0u && __builtin_expect(l <= 56u, 1) &&
            _mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el0), vk), vmask56_gen) == 0)
        {{
            datas[idx] = el0->data;
            kinds[idx] = el0->kind;
        }}
        else
        {{
            const uint64_t dk = wf_intern_l2(eng, src + o, l, h, 1u);
            const uint32_t d = (uint32_t)dk;
            const uint8_t kd = (uint8_t)(dk >> 32);
            datas[idx] = d;
            kinds[idx] = kd;
            if (__builtin_expect(wf_id_needs_dyn_line(eng, d, kd), 0))
            {{
                wf_tile_record_dyn_line_cold(eng, seg_base + idx, o);
            }}
            else if (__builtin_expect(l <= 56u, 1))
            {{
                const uint8_t sk = wf_t1_store_kind(eng, d, kd);
                const uint64_t dk_g = (uint64_t)d | ((uint64_t)sk << 32) | gen_hi;
                const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)dk_g));
                const __m512i v0 = _mm512_load_si512((const void*)el0);
                _mm512_store_si512((void*)(el0 + 1u), v0);
                _mm512_store_si512((void*)el0, entry);
            }}
        }}
    }}
}}"""

    store_4 = """                _mm512_store_si512((void*)(m_key512 + j), _mm512_mask_blend_epi64((__mmask8)0x80, vk0, vgen512));
                _mm512_store_si512((void*)(m_key512 + j + 1u), _mm512_mask_blend_epi64((__mmask8)0x80, vk1, vgen512));
                _mm512_store_si512((void*)(m_key512 + j + 2u), _mm512_mask_blend_epi64((__mmask8)0x80, vk2, vgen512));
                _mm512_store_si512((void*)(m_key512 + j + 3u), _mm512_mask_blend_epi64((__mmask8)0x80, vk3, vgen512));""" if use_mkey else ""
    store_1 = """                _mm512_store_si512((void*)(m_key512 + j), _mm512_mask_blend_epi64((__mmask8)0x80, vk, vgen512));""" if use_mkey else ""
    store_gt56 = """                _mm512_store_si512((void*)(m_key512 + j), vmiss_key);""" if use_mkey else ""

    if not is_2way:
        if use_mkey:
            loop2 = """        for (uint32_t k = 0u; k < n; k += 1u)
        {
            const uint32_t idx = ic[k];
            const WfT1LongEntry* const el = (const WfT1LongEntry*)(t1l_bytes + m_boff[k]);
            const __m512i ve = _mm512_load_si512((const void*)el);
            const __m512i vk = _mm512_load_si512((const void*)(m_key512 + k));
            datas[idx] = el->data;
            kinds[idx] = el->kind;
            const uint32_t miss = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk), vmask56_gen) != 0);
            l2_j[nl2] = (uint8_t)k;
            nl2 += miss;
        }"""
        else:
            loop2 = """        for (uint32_t k = 0u; k < n; k += 1u)
        {
            const uint32_t idx = ic[k];
            const uint32_t l = lens[idx];
            const WfT1LongEntry* const el = (const WfT1LongEntry*)(t1l_bytes + m_boff[k]);
            const __m512i ve = _mm512_load_si512((const void*)el);
            const __m512i vk_raw = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << (l <= 56u ? l : 1u)) - 1u),
                                                         _mm512_loadu_si512((const void*)(src + m_off[k])));
            const __m512i vk = _mm512_mask_blend_epi64((__mmask8)0x80, vk_raw, vgen512);
            datas[idx] = el->data;
            kinds[idx] = el->kind;
            const uint32_t miss = (uint32_t)((l > 56u) | (_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk), vmask56_gen) != 0));
            l2_j[nl2] = (uint8_t)k;
            nl2 += miss;
        }"""
    else:
        loop2 = """        for (uint32_t k = 0u; k < n; k += 1u)
        {
            const uint32_t idx = ic[k];
            const WfT1LongEntry* const el0 = (const WfT1LongEntry*)(t1l_bytes + m_boff[k]);
            const __m512i vk = _mm512_load_si512((const void*)(m_key512 + k));
            const uint32_t m0 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el0), vk), vmask56_gen) != 0);
            const uint32_t m1 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)(el0 + 1u)), vk), vmask56_gen) != 0);
            const WfT1LongEntry* const hit = el0 + m0;
            datas[idx] = hit->data;
            kinds[idx] = hit->kind;
            l2_j[nl2] = (uint8_t)k;
            nl2 += (m0 & m1);
        }"""

    return f"""{VAES_4WIDE_HELPER}
{miss_resolve}

// Dedicated 512-bit ZMM Tier-1L batch interner (4-wide VAESENC + MINI={mini} + branch-free probe + L3 dedup).
BUSTER_WF_WARM_FE
static void wf_intern_batch_t1l(WfEngine* eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t nm)
{{
    WfTile* const restrict tile = eng->tile;
    uint8_t* const restrict kinds = tile->kind + seg_base;
    const uint8_t* const restrict lens = tile->tok_len + seg_base;
    uint32_t* const restrict datas = tile->data + seg_base;
    const uint8_t* const restrict src = eng->src;
    const uint8_t* const restrict t1l_bytes = (const uint8_t*)eng->t1_long;
    const uint32_t t1l_mask = eng->t1l_mask;
    const uint64_t gen_hi = (uint64_t)eng->t1_gen << 48;
    const __m512i vmask56_gen = _mm512_setr_epi64(
        -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    const __m512i vgen512 = _mm512_set1_epi64((long long)gen_hi);
    const __m512i vmiss_key = _mm512_set1_epi8(1);
    const __m512i k1 = _mm512_set_epi64(
        (long long)UINT64_C(0x6c62272e07bb0142), (long long)UINT64_C(0x62b821756295c58d),
        (long long)UINT64_C(0x517cc1b727220a95), (long long)UINT64_C(0x9e3779b97f4a7c15),
        (long long)UINT64_C(0x94d049bb133111eb), (long long)UINT64_C(0xbf58476d1ce4e5b9),
        (long long)UINT64_C(0x2545f4914f6cdd1d), (long long)UINT64_C(0x9e3779b185ebca87));
    const __m512i k1_128_bcast = _mm512_broadcast_i32x4(_mm512_castsi512_si128(k1));
    const __m512i vidx048c = _mm512_setr_epi32(0, 4, 8, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    const __m128i vmask128 = _mm_set1_epi32((int)t1l_mask);
    (void)vmiss_key;

    __m512i m_key512[{mini}u] __attribute__((aligned(64)));
    uint32_t m_off[{mini}u] __attribute__((aligned(16)));
    uint32_t m_hash[{mini}u] __attribute__((aligned(16)));
    uint32_t m_boff[{mini}u] __attribute__((aligned(16)));
    uint8_t l2_j[{mini}u];
    uint32_t total_misses = 0u;

    for (uint32_t base = 0u; base < nm; base += {mini}u)
    {{
        const uint32_t n = (nm - base) < {mini}u ? (nm - base) : {mini}u;
        const uint16_t* const restrict ic = idxs + base;
        uint32_t j = 0u;
#pragma clang loop vectorize(disable) unroll(disable)
        for (; j + 4u <= n; j += 4u)
        {{
            const uint32_t i0 = ic[j];
            const uint32_t i1 = ic[j + 1u];
            const uint32_t i2 = ic[j + 2u];
            const uint32_t i3 = ic[j + 3u];
            const uint32_t l0 = lens[i0];
            const uint32_t l1 = lens[i1];
            const uint32_t l2 = lens[i2];
            const uint32_t l3 = lens[i3];
            if (__builtin_expect((l0 <= 56u) & (l1 <= 56u) & (l2 <= 56u) & (l3 <= 56u), 1))
            {{
                const uint32_t o0 = datas[i0];
                const uint32_t o1 = datas[i1];
                const uint32_t o2 = datas[i2];
                const uint32_t o3 = datas[i3];
                m_off[j] = o0;
                m_off[j + 1u] = o1;
                m_off[j + 2u] = o2;
                m_off[j + 3u] = o3;
                const __m512i vk0 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l0) - 1u), _mm512_loadu_si512((const void*)(src + o0)));
                const __m512i vk1 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l1) - 1u), _mm512_loadu_si512((const void*)(src + o1)));
                const __m512i vk2 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l2) - 1u), _mm512_loadu_si512((const void*)(src + o2)));
                const __m512i vk3 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l3) - 1u), _mm512_loadu_si512((const void*)(src + o3)));
{store_4}
                const __m128i vh4 = wf_t1l_hash4_zmm(vk0, vk1, vk2, vk3, k1, k1_128_bcast, vidx048c);
                const __m128i vb4 = _mm_slli_epi32(_mm_and_si128(vh4, vmask128), {boff_shift});
                _mm_store_si128((__m128i*)(m_hash + j), vh4);
                _mm_store_si128((__m128i*)(m_boff + j), vb4);
                const uint64_t b01 = (uint64_t)_mm_cvtsi128_si64(vb4);
                const uint64_t b23 = (uint64_t)_mm_extract_epi64(vb4, 1);
                __builtin_prefetch(t1l_bytes + (uint32_t)b01, 0, 3);
                __builtin_prefetch(t1l_bytes + (uint32_t)(b01 >> 32), 0, 3);
                __builtin_prefetch(t1l_bytes + (uint32_t)b23, 0, 3);
                __builtin_prefetch(t1l_bytes + (uint32_t)(b23 >> 32), 0, 3);
            }}
            else
            {{
                break;
            }}
        }}
        for (; j < n; j += 1u)
        {{
            const uint32_t idx = ic[j];
            const uint32_t l = lens[idx];
            const uint32_t o = datas[idx];
            m_off[j] = o;
            if (__builtin_expect(l <= 56u, 1))
            {{
                const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
                const uint32_t h = wf_t1l_hash_zmm(vk);
                const uint32_t boff = (h & t1l_mask) << {boff_shift};
                __builtin_prefetch(t1l_bytes + boff, 0, 3);
{store_1}
                m_hash[j] = h;
                m_boff[j] = boff;
            }}
            else
            {{
                const uint32_t h = wf_hash_long(src + o, l);
                __builtin_prefetch(eng->l2_idents + (h & BUSTER_WF_L2_MASK), 1, 3);
{store_gt56}
                m_hash[j] = h;
                m_boff[j] = 0u;
            }}
        }}

        uint32_t nl2 = 0u;
#pragma clang loop vectorize(disable) unroll(disable)
{loop2}
        if (__builtin_expect(nl2 != 0u, 0))
        {{
            total_misses += nl2;
            wf_intern_t1l_resolve_cold(eng, seg_base, ic, m_key512, m_off, m_hash, l2_j, nl2);
        }}
    }}
    eng->stats.l1_hits += (nm - total_misses);
}}"""


# r6: Pure 1-pass OOO without ANY MRU (isolates 1-pass OOO cleanly!)
R6_1PASS_NOMRU = """BUSTER_WF_WARM_FE
static __attribute__((noinline)) void wf_intern_t1l_miss_cold(
    WfEngine* restrict eng, uint32_t seg_base, uint32_t idx, uint32_t o, uint32_t l, uint32_t h, __m512i vk_g)
{
    WfTile* const restrict tile = eng->tile;
    const uint64_t dk = wf_intern_l2(eng, eng->src + o, l, h, 1u);
    const uint32_t d = (uint32_t)dk;
    const uint8_t kd = (uint8_t)(dk >> 32);
    tile->data[seg_base + idx] = d;
    tile->kind[seg_base + idx] = kd;
    if (__builtin_expect(wf_id_needs_dyn_line(eng, d, kd), 0))
    {
        wf_tile_record_dyn_line_cold(eng, seg_base + idx, o);
    }
    else if (__builtin_expect(l <= 56u, 1))
    {
        const uint8_t sk = wf_t1_store_kind(eng, d, kd);
        const uint64_t dk_g = (uint64_t)d | ((uint64_t)sk << 32) | ((uint64_t)eng->t1_gen << 48);
        const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk_g, _mm512_set1_epi64((long long)dk_g));
        _mm512_store_si512((void*)(eng->t1_long + (h & eng->t1l_mask)), entry);
    }
}

BUSTER_WF_WARM_FE
static void wf_intern_batch_t1l(WfEngine* eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t nm)
{
    WfTile* const restrict tile = eng->tile;
    uint8_t* const restrict kinds = tile->kind + seg_base;
    const uint8_t* const restrict lens = tile->tok_len + seg_base;
    uint32_t* const restrict datas = tile->data + seg_base;
    const uint8_t* const restrict src = eng->src;
    const WfT1LongEntry* const restrict t1l = eng->t1_long;
    const uint32_t t1l_mask = eng->t1l_mask;
    const uint64_t gen_hi = (uint64_t)eng->t1_gen << 48;
    const __m512i vmask56_gen = _mm512_setr_epi64(
        -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    const __m512i vgen512 = _mm512_set1_epi64((long long)gen_hi);
    uint32_t hits = 0u;

    for (uint32_t j = 0u; j < nm; j += 1u)
    {
        const uint32_t idx = idxs[j];
        const uint32_t l = lens[idx];
        const uint32_t o = datas[idx];
        if (__builtin_expect(l <= 56u, 1))
        {
            const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
            const uint32_t h = wf_t1l_hash_zmm(vk);
            const __m512i vk_g = _mm512_mask_blend_epi64((__mmask8)0x80, vk, vgen512);
            const WfT1LongEntry* const el = t1l + (h & t1l_mask);
            const __m512i ve = _mm512_load_si512((const void*)el);
            if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk_g), vmask56_gen) == 0, 1))
            {
                datas[idx] = el->data;
                kinds[idx] = el->kind;
                hits += 1u;
            }
            else
            {
                wf_intern_t1l_miss_cold(eng, seg_base, idx, o, l, h, vk_g);
            }
        }
        else
        {
            const uint32_t h = wf_hash_long(src + o, l);
            wf_intern_t1l_miss_cold(eng, seg_base, idx, o, l, h, _mm512_setzero_si512());
        }
    }
    eng->stats.l1_hits += hits;
}"""


def build_r2(src_repo, dst_repo, name):
    if os.path.exists(dst_repo):
        shutil.rmtree(dst_repo)
    shutil.copytree(src_repo, dst_repo)
    comp = os.path.join(dst_repo, "src/buster/compiler")

    if name == "r1_l3reprobe":
        replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, R1_L3_REPROBE)
    elif name == "r2_4w_m24_mkey":
        replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_4wide_variant(24, True, False))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    elif name == "r3_4w_m16_mkey":
        replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_4wide_variant(16, True, False))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    elif name == "r4_4w_m24_nomkey":
        replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_4wide_variant(24, False, False))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    elif name == "r5_2w_4w_m24":
        apply_2way_infra(comp)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_4wide_variant(24, True, True))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    elif name == "r6_1pass_nomru":
        replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, R6_1PASS_NOMRU)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    else:
        raise ValueError(name)


def main():
    base_dir = sys.argv[1]
    src_repo = os.path.join(base_dir, "repo")
    ab_dir = os.path.join(base_dir, "ab_r2")
    os.makedirs(ab_dir, exist_ok=True)
    for v in ["r1_l3reprobe", "r2_4w_m24_mkey", "r3_4w_m16_mkey", "r4_4w_m24_nomkey", "r5_2w_4w_m24", "r6_1pass_nomru"]:
        build_r2(src_repo, os.path.join(ab_dir, v), v)
        print(f"Built R2 variant: {v}")


if __name__ == "__main__":
    main()
