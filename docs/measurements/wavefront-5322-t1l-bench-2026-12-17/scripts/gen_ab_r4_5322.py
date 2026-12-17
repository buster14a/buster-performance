#!/usr/bin/env python3
"""Round 4 (3-placement) Phase C T1L finalists on benchpress (on b0c958c5):
  v0_oob_fix:      Phase A 1-way fix to wf_pp_intern_baked_zmm56 alone
  s1_mini24_1w_pm: Phase A + compact 1-wide MINI=24 using tile->intern_m_key + vporq + miss_mask + preserve_most L3 re-probe
  s2_mini32_1w_pm: Same with MINI=32
"""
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
    replace_once,
)


def make_compact_t1l(mini):
    return f"""typedef struct WfT1lBatchMissCtx WfT1lBatchMissCtx;
struct WfT1lBatchMissCtx
{{
    WfEngine* eng;
    uint32_t seg_base;
    uint32_t total_misses;
}};

BUSTER_WF_PRESERVE_FE_COLD
static void wf_intern_t1l_resolve_mask_cold(
    WfT1lBatchMissCtx* restrict mctx, const uint16_t* restrict idxs_chunk, uint32_t miss_mask)
{{
    WfEngine* const restrict eng = mctx->eng;
    const uint32_t seg_base = mctx->seg_base;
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
    const __m512i* const restrict m_key512 = (const __m512i*)tile->intern_m_key;
    const uint32_t* const restrict m_off = tile->intern_batch_off;
    const uint32_t* const restrict m_hash = tile->intern_l2_hash;
    uint32_t seen = 0u;
    mctx->total_misses += (uint32_t)__builtin_popcount(miss_mask);
    uint32_t pf = miss_mask;
    while (pf != 0u)
    {{
        const uint32_t q = (uint32_t)__builtin_ctz(pf);
        pf &= pf - 1u;
        __builtin_prefetch(eng->l2_idents + (m_hash[q] & BUSTER_WF_L2_MASK), 1, 3);
    }}
    while (miss_mask != 0u)
    {{
        const uint32_t jq = (uint32_t)__builtin_ctz(miss_mask);
        miss_mask &= miss_mask - 1u;
        const uint32_t idx = idxs_chunk[jq];
        const uint32_t l = lens[idx];
        const uint32_t o = m_off[jq];
        const uint32_t h = m_hash[jq];
        WfT1LongEntry* const el = t1l + (h & t1l_mask);
        const __m512i vk = _mm512_load_si512((const void*)(m_key512 + jq));
        if (seen != 0u && __builtin_expect(l <= 56u, 1) &&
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
        seen = 1u;
    }}
}}

// Dedicated 512-bit ZMM Tier-1L batch interner (compact 1-wide MINI={mini} + branch-free miss_mask + preserve_most cold resolve).
BUSTER_WF_WARM_FE
static void wf_intern_batch_t1l(WfEngine* eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t nm)
{{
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
    const __m512i vgen_lane7 = _mm512_setr_epi64(0LL, 0LL, 0LL, 0LL, 0LL, 0LL, 0LL, (long long)gen_hi);
    const __m512i vmiss_key = _mm512_set1_epi8(1);

    __m512i* const restrict m_key512 = (__m512i*)tile->intern_m_key;
    uint32_t* const restrict m_off = tile->intern_batch_off;
    uint32_t* const restrict m_hash = tile->intern_l2_hash;
    WfT1lBatchMissCtx mctx = {{ eng, seg_base, 0u }};

    for (uint32_t base = 0u; base < nm; base += {mini}u)
    {{
        const uint32_t n = (nm - base) < {mini}u ? (nm - base) : {mini}u;
        const uint16_t* const restrict ic = idxs + base;

        for (uint32_t j = 0u; j < n; j += 1u)
        {{
            const uint32_t idx = ic[j];
            const uint32_t l = lens[idx];
            const uint32_t o = datas[idx];
            m_off[j] = o;
            if (__builtin_expect(l <= 56u, 1))
            {{
                const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
                const uint32_t h = wf_t1l_hash_zmm(vk);
                __builtin_prefetch(t1l + (h & t1l_mask), 0, 3);
                _mm512_store_si512((void*)(m_key512 + j), _mm512_or_si512(vk, vgen_lane7));
                m_hash[j] = h;
            }}
            else
            {{
                const uint32_t h = wf_hash_long(src + o, l);
                __builtin_prefetch(eng->l2_idents + (h & BUSTER_WF_L2_MASK), 1, 3);
                _mm512_store_si512((void*)(m_key512 + j), vmiss_key);
                m_hash[j] = h;
            }}
        }}

        uint32_t miss_mask = 0u;
        for (uint32_t j = 0u; j < n; j += 1u)
        {{
            const uint32_t idx = ic[j];
            const WfT1LongEntry* const el = t1l + (m_hash[j] & t1l_mask);
            const __m512i ve = _mm512_load_si512((const void*)el);
            const __m512i vk = _mm512_load_si512((const void*)(m_key512 + j));
            datas[idx] = el->data;
            kinds[idx] = el->kind;
            const uint32_t miss = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk), vmask56_gen) != 0);
            miss_mask |= miss << j;
        }}

        if (__builtin_expect(miss_mask != 0u, 0))
        {{
            wf_intern_t1l_resolve_mask_cold(&mctx, ic, miss_mask);
        }}
    }}
    eng->stats.l1_hits += (nm - mctx.total_misses);
}}"""


def build_r4(src_repo, dst_repo, name):
    if os.path.exists(dst_repo):
        shutil.rmtree(dst_repo)
    shutil.copytree(src_repo, dst_repo)
    comp = os.path.join(dst_repo, "src/buster/compiler")
    if name == "stock":
        return
    replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
    if name == "v0_oob_fix":
        return
    elif name == "s1_mini24_1w_pm":
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_compact_t1l(24))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    elif name == "s2_mini32_1w_pm":
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_compact_t1l(32))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    else:
        raise ValueError(name)


def main():
    base_dir = sys.argv[1]
    src_repo = os.path.join(base_dir, "repo_b0c9")
    ab_dir = os.path.join(base_dir, "ab_r4")
    os.makedirs(ab_dir, exist_ok=True)
    for name in ["stock", "v0_oob_fix", "s1_mini24_1w_pm", "s2_mini32_1w_pm"]:
        build_r4(src_repo, os.path.join(ab_dir, name), name)
        print(f"Built R4 variant: {name}")


if __name__ == "__main__":
    main()
