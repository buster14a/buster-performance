#!/usr/bin/env python3
"""Round 3 Phase C T1L A/B candidates on benchpress:
  p1_1pass_pm:   Ultra-compact 1-pass OOO + BUSTER_WF_PRESERVE_FE_COLD + vporq gen
  p2_pipe4_zmm:  4-wide software-pipelined 1-pass in ZMM regs (ZERO m_key512!), 4-ahead prefetch, preserve_most
  p3_ring8_pm:   8-entry L1-resident circular ring (512B), 8-ahead prefetch, preserve_most
  p4_mini24_pm:  T1M-style MINI=24 + 4-wide VAESENC + unrolled branch-free Loop 2 + miss_mask + preserve_most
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
from gen_ab_r2_5322 import VAES_4WIDE_HELPER


P1_1PASS_PM = """typedef struct WfT1lMissCtx WfT1lMissCtx;
struct WfT1lMissCtx
{
    WfEngine* eng;
    uint32_t seg_base;
    uint32_t total_misses;
};

BUSTER_WF_PRESERVE_FE_COLD
static void wf_intern_t1l_miss_cold(
    WfT1lMissCtx* restrict ctx, uint32_t idx, uint32_t o, uint32_t l, uint32_t h, __m512i vk_g)
{
    WfEngine* const restrict eng = ctx->eng;
    WfTile* const restrict tile = eng->tile;
    const uint32_t seg_base = ctx->seg_base;
    ctx->total_misses += 1u;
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

// Dedicated 512-bit ZMM Tier-1L batch interner (1-pass OOO + preserve_most cold miss).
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
    const __m512i vgen_lane7 = _mm512_setr_epi64(0LL, 0LL, 0LL, 0LL, 0LL, 0LL, 0LL, (long long)gen_hi);
    WfT1lMissCtx ctx = { eng, seg_base, 0u };

#pragma clang loop vectorize(disable) unroll(disable)
    for (uint32_t j = 0u; j < nm; j += 1u)
    {
        const uint32_t idx = idxs[j];
        const uint32_t l = lens[idx];
        const uint32_t o = datas[idx];
        if (__builtin_expect(l <= 56u, 1))
        {
            const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
            const uint32_t h = wf_t1l_hash_zmm(vk);
            const __m512i vk_g = _mm512_or_si512(vk, vgen_lane7);
            const WfT1LongEntry* const el = t1l + (h & t1l_mask);
            const __m512i ve = _mm512_load_si512((const void*)el);
            if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk_g), vmask56_gen) == 0, 1))
            {
                datas[idx] = el->data;
                kinds[idx] = el->kind;
            }
            else
            {
                wf_intern_t1l_miss_cold(&ctx, idx, o, l, h, vk_g);
            }
        }
        else
        {
            const uint32_t h = wf_hash_long(src + o, l);
            wf_intern_t1l_miss_cold(&ctx, idx, o, l, h, _mm512_setzero_si512());
        }
    }
    eng->stats.l1_hits += (nm - ctx.total_misses);
}"""


P2_PIPE4_ZMM = VAES_4WIDE_HELPER + """
typedef struct WfT1lPipe4Ctx WfT1lPipe4Ctx;
struct WfT1lPipe4Ctx
{
    __m512i pk[4] __attribute__((aligned(64)));
    WfEngine* eng;
    uint32_t seg_base;
    uint32_t total_misses;
    uint32_t idx[4];
    uint32_t off[4];
    uint32_t len[4];
    uint32_t h[4];
};

BUSTER_WF_PRESERVE_FE_COLD
static void wf_intern_t1l_miss_one_cold(
    WfT1lPipe4Ctx* restrict ctx, uint32_t idx, uint32_t o, uint32_t l, uint32_t h, __m512i vk_g)
{
    WfEngine* const restrict eng = ctx->eng;
    WfTile* const restrict tile = eng->tile;
    const uint32_t seg_base = ctx->seg_base;
    ctx->total_misses += 1u;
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

BUSTER_WF_PRESERVE_FE_COLD
static void wf_intern_t1l_miss4_cold(WfT1lPipe4Ctx* restrict ctx, uint32_t mm)
{
    WfEngine* const restrict eng = ctx->eng;
    WfTile* const restrict tile = eng->tile;
    const uint32_t seg_base = ctx->seg_base;
    uint32_t* const restrict datas = tile->data + seg_base;
    uint8_t* const restrict kinds = tile->kind + seg_base;
    const uint8_t* const restrict src = eng->src;
    WfT1LongEntry* const restrict t1l = eng->t1_long;
    const uint32_t t1l_mask = eng->t1l_mask;
    const uint64_t gen_hi = (uint64_t)eng->t1_gen << 48;
    const __m512i vmask56_gen = _mm512_setr_epi64(
        -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    uint32_t seen = 0u;
    ctx->total_misses += (uint32_t)__builtin_popcount(mm);
    while (mm != 0u)
    {
        const uint32_t lane = (uint32_t)__builtin_ctz(mm);
        mm &= mm - 1u;
        const uint32_t idx = ctx->idx[lane];
        const uint32_t o = ctx->off[lane];
        const uint32_t l = ctx->len[lane];
        const uint32_t h = ctx->h[lane];
        const __m512i vk_g = _mm512_load_si512((const void*)(ctx->pk + lane));
        WfT1LongEntry* const el = t1l + (h & t1l_mask);
        if (seen != 0u &&
            _mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el), vk_g), vmask56_gen) == 0)
        {
            datas[idx] = el->data;
            kinds[idx] = el->kind;
        }
        else
        {
            const uint64_t dk = wf_intern_l2(eng, src + o, l, h, 1u);
            const uint32_t d = (uint32_t)dk;
            const uint8_t kd = (uint8_t)(dk >> 32);
            datas[idx] = d;
            kinds[idx] = kd;
            if (__builtin_expect(wf_id_needs_dyn_line(eng, d, kd), 0))
            {
                wf_tile_record_dyn_line_cold(eng, seg_base + idx, o);
            }
            else
            {
                const uint8_t sk = wf_t1_store_kind(eng, d, kd);
                const uint64_t dk_g = (uint64_t)d | ((uint64_t)sk << 32) | gen_hi;
                const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk_g, _mm512_set1_epi64((long long)dk_g));
                _mm512_store_si512((void*)el, entry);
            }
        }
        seen = 1u;
    }
}

// 4-wide software-pipelined 1-pass Tier-1L interner (ZERO m_key512 buffer; 4-ahead prefetch in ZMMs).
BUSTER_WF_WARM_FE
static void wf_intern_batch_t1l(WfEngine* eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t nm)
{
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
    const __m512i vgen_lane7 = _mm512_setr_epi64(0LL, 0LL, 0LL, 0LL, 0LL, 0LL, 0LL, (long long)gen_hi);
    const __m512i k1 = _mm512_set_epi64(
        (long long)UINT64_C(0x6c62272e07bb0142), (long long)UINT64_C(0x62b821756295c58d),
        (long long)UINT64_C(0x517cc1b727220a95), (long long)UINT64_C(0x9e3779b97f4a7c15),
        (long long)UINT64_C(0x94d049bb133111eb), (long long)UINT64_C(0xbf58476d1ce4e5b9),
        (long long)UINT64_C(0x2545f4914f6cdd1d), (long long)UINT64_C(0x9e3779b185ebca87));
    const __m512i k1_128_bcast = _mm512_broadcast_i32x4(_mm512_castsi512_si128(k1));
    const __m512i vidx048c = _mm512_setr_epi32(0, 4, 8, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    const __m128i vmask128 = _mm_set1_epi32((int)t1l_mask);
    WfT1lPipe4Ctx ctx;
    ctx.eng = eng;
    ctx.seg_base = seg_base;
    ctx.total_misses = 0u;

    uint32_t j = 0u;
    if (nm >= 4u)
    {
        uint32_t pi0 = idxs[0], pi1 = idxs[1], pi2 = idxs[2], pi3 = idxs[3];
        uint32_t pl0 = lens[pi0], pl1 = lens[pi1], pl2 = lens[pi2], pl3 = lens[pi3];
        if (__builtin_expect((pl0 <= 56u) & (pl1 <= 56u) & (pl2 <= 56u) & (pl3 <= 56u), 1))
        {
            uint32_t po0 = datas[pi0], po1 = datas[pi1], po2 = datas[pi2], po3 = datas[pi3];
            __m512i pk0 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << pl0) - 1u), _mm512_loadu_si512((const void*)(src + po0)));
            __m512i pk1 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << pl1) - 1u), _mm512_loadu_si512((const void*)(src + po1)));
            __m512i pk2 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << pl2) - 1u), _mm512_loadu_si512((const void*)(src + po2)));
            __m512i pk3 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << pl3) - 1u), _mm512_loadu_si512((const void*)(src + po3)));
            __m128i ph4 = wf_t1l_hash4_zmm(pk0, pk1, pk2, pk3, k1, k1_128_bcast, vidx048c);
            __m128i pb4 = _mm_slli_epi32(_mm_and_si128(ph4, vmask128), 6);
            uint64_t pb01 = (uint64_t)_mm_cvtsi128_si64(pb4);
            uint64_t pb23 = (uint64_t)_mm_extract_epi64(pb4, 1);
            __builtin_prefetch(t1l_bytes + (uint32_t)pb01, 0, 3);
            __builtin_prefetch(t1l_bytes + (uint32_t)(pb01 >> 32), 0, 3);
            __builtin_prefetch(t1l_bytes + (uint32_t)pb23, 0, 3);
            __builtin_prefetch(t1l_bytes + (uint32_t)(pb23 >> 32), 0, 3);
            pk0 = _mm512_or_si512(pk0, vgen_lane7);
            pk1 = _mm512_or_si512(pk1, vgen_lane7);
            pk2 = _mm512_or_si512(pk2, vgen_lane7);
            pk3 = _mm512_or_si512(pk3, vgen_lane7);
            j = 4u;

#pragma clang loop vectorize(disable) unroll(disable)
            for (; j + 4u <= nm; j += 4u)
            {
                const uint32_t ni0 = idxs[j], ni1 = idxs[j + 1u], ni2 = idxs[j + 2u], ni3 = idxs[j + 3u];
                const uint32_t nl0 = lens[ni0], nl1 = lens[ni1], nl2 = lens[ni2], nl3 = lens[ni3];
                if (__builtin_expect((nl0 > 56u) | (nl1 > 56u) | (nl2 > 56u) | (nl3 > 56u), 0))
                {
                    break;
                }
                const uint32_t no0 = datas[ni0], no1 = datas[ni1], no2 = datas[ni2], no3 = datas[ni3];
                const __m512i nk0 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << nl0) - 1u), _mm512_loadu_si512((const void*)(src + no0)));
                const __m512i nk1 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << nl1) - 1u), _mm512_loadu_si512((const void*)(src + no1)));
                const __m512i nk2 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << nl2) - 1u), _mm512_loadu_si512((const void*)(src + no2)));
                const __m512i nk3 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << nl3) - 1u), _mm512_loadu_si512((const void*)(src + no3)));
                const __m128i nh4 = wf_t1l_hash4_zmm(nk0, nk1, nk2, nk3, k1, k1_128_bcast, vidx048c);
                const __m128i nb4 = _mm_slli_epi32(_mm_and_si128(nh4, vmask128), 6);
                const uint64_t nb01 = (uint64_t)_mm_cvtsi128_si64(nb4);
                const uint64_t nb23 = (uint64_t)_mm_extract_epi64(nb4, 1);
                __builtin_prefetch(t1l_bytes + (uint32_t)nb01, 0, 3);
                __builtin_prefetch(t1l_bytes + (uint32_t)(nb01 >> 32), 0, 3);
                __builtin_prefetch(t1l_bytes + (uint32_t)nb23, 0, 3);
                __builtin_prefetch(t1l_bytes + (uint32_t)(nb23 >> 32), 0, 3);

                const WfT1LongEntry* const e0 = (const WfT1LongEntry*)(t1l_bytes + (uint32_t)pb01);
                const WfT1LongEntry* const e1 = (const WfT1LongEntry*)(t1l_bytes + (uint32_t)(pb01 >> 32));
                const WfT1LongEntry* const e2 = (const WfT1LongEntry*)(t1l_bytes + (uint32_t)pb23);
                const WfT1LongEntry* const e3 = (const WfT1LongEntry*)(t1l_bytes + (uint32_t)(pb23 >> 32));
                const uint32_t m0 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)e0), pk0), vmask56_gen) != 0);
                const uint32_t m1 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)e1), pk1), vmask56_gen) != 0);
                const uint32_t m2 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)e2), pk2), vmask56_gen) != 0);
                const uint32_t m3 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)e3), pk3), vmask56_gen) != 0);
                datas[pi0] = e0->data; kinds[pi0] = e0->kind;
                datas[pi1] = e1->data; kinds[pi1] = e1->kind;
                datas[pi2] = e2->data; kinds[pi2] = e2->kind;
                datas[pi3] = e3->data; kinds[pi3] = e3->kind;
                const uint32_t mm = m0 | (m1 << 1) | (m2 << 2) | (m3 << 3);
                if (__builtin_expect(mm != 0u, 0))
                {
                    _mm512_store_si512((void*)(ctx.pk + 0), pk0);
                    _mm512_store_si512((void*)(ctx.pk + 1), pk1);
                    _mm512_store_si512((void*)(ctx.pk + 2), pk2);
                    _mm512_store_si512((void*)(ctx.pk + 3), pk3);
                    _mm_storeu_si128((__m128i*)ctx.h, ph4);
                    ctx.idx[0] = pi0; ctx.idx[1] = pi1; ctx.idx[2] = pi2; ctx.idx[3] = pi3;
                    ctx.off[0] = po0; ctx.off[1] = po1; ctx.off[2] = po2; ctx.off[3] = po3;
                    ctx.len[0] = pl0; ctx.len[1] = pl1; ctx.len[2] = pl2; ctx.len[3] = pl3;
                    wf_intern_t1l_miss4_cold(&ctx, mm);
                }

                pi0 = ni0; pi1 = ni1; pi2 = ni2; pi3 = ni3;
                po0 = no0; po1 = no1; po2 = no2; po3 = no3;
                pl0 = nl0; pl1 = nl1; pl2 = nl2; pl3 = nl3;
                pk0 = _mm512_or_si512(nk0, vgen_lane7);
                pk1 = _mm512_or_si512(nk1, vgen_lane7);
                pk2 = _mm512_or_si512(nk2, vgen_lane7);
                pk3 = _mm512_or_si512(nk3, vgen_lane7);
                ph4 = nh4;
                pb01 = nb01;
                pb23 = nb23;
            }

            const WfT1LongEntry* const e0 = (const WfT1LongEntry*)(t1l_bytes + (uint32_t)pb01);
            const WfT1LongEntry* const e1 = (const WfT1LongEntry*)(t1l_bytes + (uint32_t)(pb01 >> 32));
            const WfT1LongEntry* const e2 = (const WfT1LongEntry*)(t1l_bytes + (uint32_t)pb23);
            const WfT1LongEntry* const e3 = (const WfT1LongEntry*)(t1l_bytes + (uint32_t)(pb23 >> 32));
            const uint32_t m0 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)e0), pk0), vmask56_gen) != 0);
            const uint32_t m1 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)e1), pk1), vmask56_gen) != 0);
            const uint32_t m2 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)e2), pk2), vmask56_gen) != 0);
            const uint32_t m3 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)e3), pk3), vmask56_gen) != 0);
            datas[pi0] = e0->data; kinds[pi0] = e0->kind;
            datas[pi1] = e1->data; kinds[pi1] = e1->kind;
            datas[pi2] = e2->data; kinds[pi2] = e2->kind;
            datas[pi3] = e3->data; kinds[pi3] = e3->kind;
            const uint32_t mm = m0 | (m1 << 1) | (m2 << 2) | (m3 << 3);
            if (__builtin_expect(mm != 0u, 0))
            {
                _mm512_store_si512((void*)(ctx.pk + 0), pk0);
                _mm512_store_si512((void*)(ctx.pk + 1), pk1);
                _mm512_store_si512((void*)(ctx.pk + 2), pk2);
                _mm512_store_si512((void*)(ctx.pk + 3), pk3);
                _mm_storeu_si128((__m128i*)ctx.h, ph4);
                ctx.idx[0] = pi0; ctx.idx[1] = pi1; ctx.idx[2] = pi2; ctx.idx[3] = pi3;
                ctx.off[0] = po0; ctx.off[1] = po1; ctx.off[2] = po2; ctx.off[3] = po3;
                ctx.len[0] = pl0; ctx.len[1] = pl1; ctx.len[2] = pl2; ctx.len[3] = pl3;
                wf_intern_t1l_miss4_cold(&ctx, mm);
            }
        }
    }

#pragma clang loop vectorize(disable) unroll(disable)
    for (; j < nm; j += 1u)
    {
        const uint32_t idx = idxs[j];
        const uint32_t l = lens[idx];
        const uint32_t o = datas[idx];
        if (__builtin_expect(l <= 56u, 1))
        {
            const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
            const uint32_t h = wf_t1l_hash_zmm(vk);
            const __m512i vk_g = _mm512_or_si512(vk, vgen_lane7);
            const WfT1LongEntry* const el = (const WfT1LongEntry*)(t1l_bytes + ((h & t1l_mask) << 6));
            const __m512i ve = _mm512_load_si512((const void*)el);
            if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk_g), vmask56_gen) == 0, 1))
            {
                datas[idx] = el->data;
                kinds[idx] = el->kind;
            }
            else
            {
                wf_intern_t1l_miss_one_cold(&ctx, idx, o, l, h, vk_g);
            }
        }
        else
        {
            const uint32_t h = wf_hash_long(src + o, l);
            wf_intern_t1l_miss_one_cold(&ctx, idx, o, l, h, _mm512_setzero_si512());
        }
    }
    eng->stats.l1_hits += (nm - ctx.total_misses);
}"""


P3_RING8_PM = """typedef struct WfT1lRingCtx WfT1lRingCtx;
struct WfT1lRingCtx
{
    WfEngine* eng;
    uint32_t seg_base;
    uint32_t total_misses;
};

BUSTER_WF_PRESERVE_FE_COLD
static void wf_intern_t1l_ring_miss_cold(
    WfT1lRingCtx* restrict ctx, uint32_t idx, uint32_t o, uint32_t l, uint32_t h, __m512i vk_g)
{
    WfEngine* const restrict eng = ctx->eng;
    WfTile* const restrict tile = eng->tile;
    const uint32_t seg_base = ctx->seg_base;
    WfT1LongEntry* const el = eng->t1_long + (h & eng->t1l_mask);
    const __m512i vmask56_gen = _mm512_setr_epi64(
        -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    ctx->total_misses += 1u;
    if (__builtin_expect(l <= 56u, 1) &&
        _mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el), vk_g), vmask56_gen) == 0)
    {
        tile->data[seg_base + idx] = el->data;
        tile->kind[seg_base + idx] = el->kind;
    }
    else
    {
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
            _mm512_store_si512((void*)el, entry);
        }
    }
}

// 8-entry L1-resident circular ring Tier-1L interner (8-ahead prefetch, preserve_most cold miss).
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
    const __m512i vgen_lane7 = _mm512_setr_epi64(0LL, 0LL, 0LL, 0LL, 0LL, 0LL, 0LL, (long long)gen_hi);
    const __m512i vmiss_key = _mm512_set1_epi8(1);
    WfT1lRingCtx ctx = { eng, seg_base, 0u };

    __m512i r_vk[8u] __attribute__((aligned(64)));
    uint32_t r_idx[8u];
    uint32_t r_off[8u];
    uint32_t r_len[8u];
    uint32_t r_h[8u];

    const uint32_t pre = nm < 8u ? nm : 8u;
    for (uint32_t j = 0u; j < pre; j += 1u)
    {
        const uint32_t idx = idxs[j];
        const uint32_t l = lens[idx];
        const uint32_t o = datas[idx];
        r_idx[j] = idx;
        r_off[j] = o;
        r_len[j] = l;
        if (__builtin_expect(l <= 56u, 1))
        {
            const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
            const uint32_t h = wf_t1l_hash_zmm(vk);
            __builtin_prefetch(t1l + (h & t1l_mask), 0, 3);
            _mm512_store_si512((void*)(r_vk + j), _mm512_or_si512(vk, vgen_lane7));
            r_h[j] = h;
        }
        else
        {
            const uint32_t h = wf_hash_long(src + o, l);
            __builtin_prefetch(eng->l2_idents + (h & BUSTER_WF_L2_MASK), 1, 3);
            _mm512_store_si512((void*)(r_vk + j), vmiss_key);
            r_h[j] = h;
        }
    }

#pragma clang loop vectorize(disable) unroll(disable)
    for (uint32_t j = pre; j < nm; j += 1u)
    {
        const uint32_t s = j & 7u;
        const uint32_t pidx = r_idx[s];
        const uint32_t ph = r_h[s];
        const __m512i pvk = _mm512_load_si512((const void*)(r_vk + s));
        const WfT1LongEntry* const el = t1l + (ph & t1l_mask);
        const __m512i ve = _mm512_load_si512((const void*)el);
        if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(ve, pvk), vmask56_gen) == 0, 1))
        {
            datas[pidx] = el->data;
            kinds[pidx] = el->kind;
        }
        else
        {
            wf_intern_t1l_ring_miss_cold(&ctx, pidx, r_off[s], r_len[s], ph, pvk);
        }

        const uint32_t idx = idxs[j];
        const uint32_t l = lens[idx];
        const uint32_t o = datas[idx];
        r_idx[s] = idx;
        r_off[s] = o;
        r_len[s] = l;
        if (__builtin_expect(l <= 56u, 1))
        {
            const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
            const uint32_t h = wf_t1l_hash_zmm(vk);
            __builtin_prefetch(t1l + (h & t1l_mask), 0, 3);
            _mm512_store_si512((void*)(r_vk + s), _mm512_or_si512(vk, vgen_lane7));
            r_h[s] = h;
        }
        else
        {
            const uint32_t h = wf_hash_long(src + o, l);
            __builtin_prefetch(eng->l2_idents + (h & BUSTER_WF_L2_MASK), 1, 3);
            _mm512_store_si512((void*)(r_vk + s), vmiss_key);
            r_h[s] = h;
        }
    }

    for (uint32_t j = nm - pre; j < nm; j += 1u)
    {
        const uint32_t s = j & 7u;
        const uint32_t pidx = r_idx[s];
        const uint32_t ph = r_h[s];
        const __m512i pvk = _mm512_load_si512((const void*)(r_vk + s));
        const WfT1LongEntry* const el = t1l + (ph & t1l_mask);
        const __m512i ve = _mm512_load_si512((const void*)el);
        if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(ve, pvk), vmask56_gen) == 0, 1))
        {
            datas[pidx] = el->data;
            kinds[pidx] = el->kind;
        }
        else
        {
            wf_intern_t1l_ring_miss_cold(&ctx, pidx, r_off[s], r_len[s], ph, pvk);
        }
    }
    eng->stats.l1_hits += (nm - ctx.total_misses);
}"""


P4_MINI24_PM = VAES_4WIDE_HELPER + """
typedef struct WfT1lBatchMissCtx WfT1lBatchMissCtx;
struct WfT1lBatchMissCtx
{
    WfEngine* eng;
    uint32_t seg_base;
    uint32_t total_misses;
    const __m512i* b_vk;
    const uint32_t* b_off;
    const uint32_t* b_hash;
};

BUSTER_WF_PRESERVE_FE_COLD
static void wf_intern_t1l_resolve_mask_cold(
    WfT1lBatchMissCtx* restrict mctx, const uint16_t* restrict idxs_chunk, uint32_t miss_mask)
{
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
    const __m512i* const restrict b_vk = mctx->b_vk;
    const uint32_t* const restrict b_off = mctx->b_off;
    const uint32_t* const restrict b_hash = mctx->b_hash;
    uint32_t seen = 0u;
    mctx->total_misses += (uint32_t)__builtin_popcount(miss_mask);
    uint32_t pf = miss_mask;
    while (pf != 0u)
    {
        const uint32_t q = (uint32_t)__builtin_ctz(pf);
        pf &= pf - 1u;
        __builtin_prefetch(eng->l2_idents + (b_hash[q] & BUSTER_WF_L2_MASK), 1, 3);
    }
    while (miss_mask != 0u)
    {
        const uint32_t jq = (uint32_t)__builtin_ctz(miss_mask);
        miss_mask &= miss_mask - 1u;
        const uint32_t idx = idxs_chunk[jq];
        const uint32_t l = lens[idx];
        const uint32_t o = b_off[jq];
        const uint32_t h = b_hash[jq];
        WfT1LongEntry* const el = t1l + (h & t1l_mask);
        const __m512i vk = _mm512_load_si512((const void*)(b_vk + jq));
        if (seen != 0u && __builtin_expect(l <= 56u, 1) &&
            _mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el), vk), vmask56_gen) == 0)
        {
            datas[idx] = el->data;
            kinds[idx] = el->kind;
        }
        else
        {
            const uint64_t dk = wf_intern_l2(eng, src + o, l, h, 1u);
            const uint32_t d = (uint32_t)dk;
            const uint8_t kd = (uint8_t)(dk >> 32);
            datas[idx] = d;
            kinds[idx] = kd;
            if (__builtin_expect(wf_id_needs_dyn_line(eng, d, kd), 0))
            {
                wf_tile_record_dyn_line_cold(eng, seg_base + idx, o);
            }
            else if (__builtin_expect(l <= 56u, 1))
            {
                const uint8_t sk = wf_t1_store_kind(eng, d, kd);
                const uint64_t dk_g = (uint64_t)d | ((uint64_t)sk << 32) | gen_hi;
                const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)dk_g));
                _mm512_store_si512((void*)el, entry);
            }
        }
        seen = 1u;
    }
}

// T1M-style MINI=24 Tier-1L batch interner (4-wide VAESENC + branch-free miss_mask + preserve_most cold resolve).
BUSTER_WF_WARM_FE
static void wf_intern_batch_t1l(WfEngine* eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t nm)
{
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
    const __m512i vgen_lane7 = _mm512_setr_epi64(0LL, 0LL, 0LL, 0LL, 0LL, 0LL, 0LL, (long long)gen_hi);
    const __m512i vmiss_key = _mm512_set1_epi8(1);
    const __m512i k1 = _mm512_set_epi64(
        (long long)UINT64_C(0x6c62272e07bb0142), (long long)UINT64_C(0x62b821756295c58d),
        (long long)UINT64_C(0x517cc1b727220a95), (long long)UINT64_C(0x9e3779b97f4a7c15),
        (long long)UINT64_C(0x94d049bb133111eb), (long long)UINT64_C(0xbf58476d1ce4e5b9),
        (long long)UINT64_C(0x2545f4914f6cdd1d), (long long)UINT64_C(0x9e3779b185ebca87));
    const __m512i k1_128_bcast = _mm512_broadcast_i32x4(_mm512_castsi512_si128(k1));
    const __m512i vidx048c = _mm512_setr_epi32(0, 4, 8, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    const __m128i vmask128 = _mm_set1_epi32((int)t1l_mask);

    __m512i b_vk[BUSTER_WF_T1_MINI] __attribute__((aligned(64)));
    uint32_t b_off[BUSTER_WF_T1_MINI] __attribute__((aligned(64)));
    uint32_t b_hash[BUSTER_WF_T1_MINI] __attribute__((aligned(64)));
    uint32_t b_boff[BUSTER_WF_T1_MINI] __attribute__((aligned(64)));
    WfT1lBatchMissCtx mctx = { eng, seg_base, 0u, b_vk, b_off, b_hash };

    for (uint32_t base = 0u; base < nm; base += BUSTER_WF_T1_MINI)
    {
        const uint32_t n = (nm - base) < BUSTER_WF_T1_MINI ? (nm - base) : BUSTER_WF_T1_MINI;
        const uint16_t* const restrict ic = idxs + base;
        uint32_t j = 0u;
#pragma clang loop vectorize(disable) unroll(disable)
        for (; j + 4u <= n; j += 4u)
        {
            const uint32_t i0 = ic[j];
            const uint32_t i1 = ic[j + 1u];
            const uint32_t i2 = ic[j + 2u];
            const uint32_t i3 = ic[j + 3u];
            const uint32_t l0 = lens[i0];
            const uint32_t l1 = lens[i1];
            const uint32_t l2 = lens[i2];
            const uint32_t l3 = lens[i3];
            if (__builtin_expect((l0 <= 56u) & (l1 <= 56u) & (l2 <= 56u) & (l3 <= 56u), 1))
            {
                const uint32_t o0 = datas[i0];
                const uint32_t o1 = datas[i1];
                const uint32_t o2 = datas[i2];
                const uint32_t o3 = datas[i3];
                b_off[j] = o0;
                b_off[j + 1u] = o1;
                b_off[j + 2u] = o2;
                b_off[j + 3u] = o3;
                const __m512i vk0 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l0) - 1u), _mm512_loadu_si512((const void*)(src + o0)));
                const __m512i vk1 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l1) - 1u), _mm512_loadu_si512((const void*)(src + o1)));
                const __m512i vk2 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l2) - 1u), _mm512_loadu_si512((const void*)(src + o2)));
                const __m512i vk3 = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l3) - 1u), _mm512_loadu_si512((const void*)(src + o3)));
                _mm512_store_si512((void*)(b_vk + j), _mm512_or_si512(vk0, vgen_lane7));
                _mm512_store_si512((void*)(b_vk + j + 1u), _mm512_or_si512(vk1, vgen_lane7));
                _mm512_store_si512((void*)(b_vk + j + 2u), _mm512_or_si512(vk2, vgen_lane7));
                _mm512_store_si512((void*)(b_vk + j + 3u), _mm512_or_si512(vk3, vgen_lane7));
                const __m128i vh4 = wf_t1l_hash4_zmm(vk0, vk1, vk2, vk3, k1, k1_128_bcast, vidx048c);
                const __m128i vb4 = _mm_slli_epi32(_mm_and_si128(vh4, vmask128), 6);
                _mm_store_si128((__m128i*)(b_hash + j), vh4);
                _mm_store_si128((__m128i*)(b_boff + j), vb4);
                const uint64_t b01 = (uint64_t)_mm_cvtsi128_si64(vb4);
                const uint64_t b23 = (uint64_t)_mm_extract_epi64(vb4, 1);
                __builtin_prefetch(t1l_bytes + (uint32_t)b01, 0, 3);
                __builtin_prefetch(t1l_bytes + (uint32_t)(b01 >> 32), 0, 3);
                __builtin_prefetch(t1l_bytes + (uint32_t)b23, 0, 3);
                __builtin_prefetch(t1l_bytes + (uint32_t)(b23 >> 32), 0, 3);
            }
            else
            {
                break;
            }
        }
#pragma clang loop vectorize(disable) unroll(disable)
        for (; j < n; j += 1u)
        {
            const uint32_t idx = ic[j];
            const uint32_t l = lens[idx];
            const uint32_t o = datas[idx];
            b_off[j] = o;
            if (__builtin_expect(l <= 56u, 1))
            {
                const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
                const uint32_t h = wf_t1l_hash_zmm(vk);
                const uint32_t boff = (h & t1l_mask) << 6;
                __builtin_prefetch(t1l_bytes + boff, 0, 3);
                _mm512_store_si512((void*)(b_vk + j), _mm512_or_si512(vk, vgen_lane7));
                b_hash[j] = h;
                b_boff[j] = boff;
            }
            else
            {
                const uint32_t h = wf_hash_long(src + o, l);
                __builtin_prefetch(eng->l2_idents + (h & BUSTER_WF_L2_MASK), 1, 3);
                _mm512_store_si512((void*)(b_vk + j), vmiss_key);
                b_hash[j] = h;
                b_boff[j] = 0u;
            }
        }

        uint32_t miss_mask = 0u;
        for (uint32_t k = 0u; k < n; k += 1u)
        {
            const uint32_t idx = ic[k];
            const WfT1LongEntry* const el = (const WfT1LongEntry*)(t1l_bytes + b_boff[k]);
            const __m512i ve = _mm512_load_si512((const void*)el);
            const __m512i vk = _mm512_load_si512((const void*)(b_vk + k));
            datas[idx] = el->data;
            kinds[idx] = el->kind;
            const uint32_t miss = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk), vmask56_gen) != 0);
            miss_mask |= miss << k;
        }
        if (__builtin_expect(miss_mask != 0u, 0))
        {
            wf_intern_t1l_resolve_mask_cold(&mctx, ic, miss_mask);
        }
    }
    eng->stats.l1_hits += (nm - mctx.total_misses);
}"""


VARIANTS = {
    "p1_1pass_pm": P1_1PASS_PM,
    "p2_pipe4_zmm": P2_PIPE4_ZMM,
    "p3_ring8_pm": P3_RING8_PM,
    "p4_mini24_pm": P4_MINI24_PM,
}


def build_r3(src_repo, dst_repo, name):
    if os.path.exists(dst_repo):
        shutil.rmtree(dst_repo)
    shutil.copytree(src_repo, dst_repo)
    comp = os.path.join(dst_repo, "src/buster/compiler")
    replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
    replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, VARIANTS[name])
    replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)


def main():
    base_dir = sys.argv[1]
    src_repo = os.path.join(base_dir, "repo")
    ab_dir = os.path.join(base_dir, "ab_r3")
    os.makedirs(ab_dir, exist_ok=True)
    for name in VARIANTS:
        build_r3(src_repo, os.path.join(ab_dir, name), name)
        print(f"Built R3 variant: {name}")


if __name__ == "__main__":
    main()
