#!/usr/bin/env python3
"""Generate 6 clean Phase C T1L variants + V0 (Phase A OOB fix only) in ~/buster-fast-bench/5322-agy/ab/
for a 9700X head-to-head shootout (all 100% single-return, bit-identical .o)."""
import os
import shutil
import sys


def replace_once(path, old, new):
    with open(path, "r", encoding="utf-8") as f:
        text = f.read()
    cnt = text.count(old)
    if cnt != 1:
        raise RuntimeError(f"{path}: expected 1 occurrence, found {cnt} for:\n{old[:200]}")
    with open(path, "w", encoding="utf-8") as f:
        f.write(text.replace(old, new, 1))


# Common Phase A 1-way fix for c_wavefront_pp.c:316
PP_ZMM56_OLD = """static __attribute__((noinline)) uint64_t wf_pp_intern_baked_zmm56(
    WfEngine* eng, __m512i vk, uint32_t len)
{
    const uint32_t hash = wf_t1l_hash_zmm(vk);
    const uint32_t sl0 = (hash & eng->t1l_mask) << 1;
    WfT1LongEntry* const el0 = eng->t1_long + sl0;
    const __m512i vk_g = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)((uint64_t)eng->t1_gen << 48)));
    const __m512i vm = _mm512_setr_epi64(-1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    uint64_t ret;
    if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el0), vk_g), vm) == 0, 1))
    {
        ret = wf_pp_finish_baked(eng, (uint64_t)el0->data | ((uint64_t)el0->kind << 32));
    }
    else if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)(el0 + 1u)), vk_g), vm) == 0, 1))
    {
        ret = wf_pp_finish_baked(eng, (uint64_t)el0[1].data | ((uint64_t)el0[1].kind << 32));
    }
    else
    {
        uint8_t padded[64] __attribute__((aligned(64)));
        _mm512_store_si512((void*)padded, vk);
        const uint64_t res = wf_intern_l2(eng, padded, len, hash, 1u);
        const uint32_t id = (uint32_t)res;
        const uint8_t kind = (uint8_t)(res >> 32);
        if (id != 0u && !wf_id_needs_dyn_line(eng, id, kind))
        {
            wf_t1l_install_zmm(eng, hash, vk, id, kind);
        }
        ret = res;
    }
    return ret;
}"""

PP_ZMM56_1WAY = """static __attribute__((noinline)) uint64_t wf_pp_intern_baked_zmm56(
    WfEngine* eng, __m512i vk, uint32_t len)
{
    const uint32_t hash = wf_t1l_hash_zmm(vk);
    const WfT1LongEntry* const el0 = eng->t1_long + (hash & eng->t1l_mask);
    const __m512i vk_g = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)((uint64_t)eng->t1_gen << 48)));
    const __m512i vm = _mm512_setr_epi64(-1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    uint64_t ret;
    if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el0), vk_g), vm) == 0, 1))
    {
        ret = wf_pp_finish_baked(eng, (uint64_t)el0->data | ((uint64_t)el0->kind << 32));
    }
    else
    {
        uint8_t padded[64] __attribute__((aligned(64)));
        _mm512_store_si512((void*)padded, vk);
        const uint64_t res = wf_intern_l2(eng, padded, len, hash, 1u);
        const uint32_t id = (uint32_t)res;
        const uint8_t kind = (uint8_t)(res >> 32);
        if (id != 0u && !wf_id_needs_dyn_line(eng, id, kind))
        {
            wf_t1l_install_zmm(eng, hash, vk, id, kind);
        }
        ret = res;
    }
    return ret;
}"""

# 2-way lockstep changes across c_wavefront.c, c_wavefront_intern.c, c_wavefront_pp.c
# Keep exact same footprint: t1l_size entries total = (t1l_size >> 1) sets x 2 ways!
# eng->t1l_mask = (t1l_size >> 1) - 1u; slot pair = (hash & eng->t1l_mask) << 1.
def apply_2way_infra(comp):
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """        eng->t1l_mask = t1l_size - 1u;
        eng->t1_long = (WfT1LongEntry*)wf_slab_alloc(is_unity ? hs : med_ws, t1l_bytes, 64u);""",
        """        eng->t1l_mask = (t1l_size >> 1) - 1u;
        eng->t1_long = (WfT1LongEntry*)wf_slab_alloc(is_unity ? hs : med_ws, t1l_bytes, 128u);""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """            memset(eng->t1_long, 0, (size_t)(eng->t1l_mask + 1u) * sizeof(WfT1LongEntry));""",
        """            memset(eng->t1_long, 0, (size_t)(eng->t1l_mask + 1u) * 2u * sizeof(WfT1LongEntry));""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_intern.c"),
        """static inline __attribute__((always_inline)) void wf_t1l_evict_zmm(WfEngine* eng, uint32_t hash)
{
    eng->t1_long[hash & eng->t1l_mask].gen = 0u;
}

static inline __attribute__((always_inline)) void wf_t1l_install_zmm(
    WfEngine* eng, uint32_t hash, __m512i vk, uint32_t data, uint8_t kind)
{
    kind = wf_t1_store_kind(eng, data, kind);
    const uint32_t sl0 = hash & eng->t1l_mask;
    const uint16_t t1_gen = eng->t1_gen;
    const uint64_t dk_g = (uint64_t)data | ((uint64_t)kind << 32) | ((uint64_t)t1_gen << 48);
    const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)dk_g));
    _mm512_store_si512((void*)(eng->t1_long + sl0), entry);
}""",
        """static inline __attribute__((always_inline)) void wf_t1l_evict_zmm(WfEngine* eng, uint32_t hash)
{
    WfT1LongEntry* const el0 = eng->t1_long + ((hash & eng->t1l_mask) << 1);
    el0[0].gen = 0u;
    el0[1].gen = 0u;
}

static inline __attribute__((always_inline)) void wf_t1l_install_zmm(
    WfEngine* eng, uint32_t hash, __m512i vk, uint32_t data, uint8_t kind)
{
    kind = wf_t1_store_kind(eng, data, kind);
    WfT1LongEntry* const el0 = eng->t1_long + ((hash & eng->t1l_mask) << 1);
    const uint16_t t1_gen = eng->t1_gen;
    const uint64_t dk_g = (uint64_t)data | ((uint64_t)kind << 32) | ((uint64_t)t1_gen << 48);
    const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)dk_g));
    const __m512i vm = _mm512_setr_epi64(-1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    const __m512i v0 = _mm512_load_si512((const void*)el0);
    if (_mm512_test_epi64_mask(_mm512_xor_si512(v0, entry), vm) == 0u)
    {
        _mm512_store_si512((void*)el0, entry);
    }
    else
    {
        _mm512_store_si512((void*)(el0 + 1u), v0);
        _mm512_store_si512((void*)el0, entry);
    }
}""",
    )
    # Bloom-hit lookups (2 sites in c_wavefront_intern.c)
    old_bloom_block = """                    const uint32_t sl0 = hash & eng->t1l_mask;
                    const WfT1LongEntry* const el0 = eng->t1_long + sl0;
                    const __m512i ev = _mm512_load_si512((const void*)el0);
                    const __m512i vk_g = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)((uint64_t)eng->t1_gen << 48)));
                    const __m512i diff = _mm512_xor_si512(ev, vk_g);
                    const __m512i mask = _mm512_setr_epi64(-1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
                    if (__builtin_expect(_mm512_test_epi64_mask(diff, mask) == 0u, 1))
                    {
                        result = el0->data;
                    }
                    else
                    {
                        result = wf_lookup_ident_ro_hash(eng, name, name_len, hash);
                    }"""
    new_bloom_block = """                    const uint32_t sl0 = (hash & eng->t1l_mask) << 1;
                    const WfT1LongEntry* const el0 = eng->t1_long + sl0;
                    const __m512i ev0 = _mm512_load_si512((const void*)el0);
                    const __m512i vk_g = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)((uint64_t)eng->t1_gen << 48)));
                    const __m512i mask = _mm512_setr_epi64(-1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
                    if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(ev0, vk_g), mask) == 0u, 1))
                    {
                        result = el0->data;
                    }
                    else if (_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)(el0 + 1u)), vk_g), mask) == 0u)
                    {
                        result = el0[1].data;
                    }
                    else
                    {
                        result = wf_lookup_ident_ro_hash(eng, name, name_len, hash);
                    }"""
    path = os.path.join(comp, "c_wavefront_intern.c")
    with open(path, "r", encoding="utf-8") as f:
        t = f.read()
    assert t.count(old_bloom_block) == 2, f"Expected 2 bloom blocks, got {t.count(old_bloom_block)}"
    with open(path, "w", encoding="utf-8") as f:
        f.write(t.replace(old_bloom_block, new_bloom_block))


OLD_BATCH_T1L = """// Dedicated 512-bit ZMM Tier-1L batch interner for >24B identifiers (zero T1 pollution!).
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
                const __m512i vk = _mm512_load_si512((const void*)(m_key512 + jq));
                const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)(dk | gen_hi)));
                _mm512_store_si512((void*)(t1l + (h & t1l_mask)), entry);
            }
        }
    }
}"""

OLD_TILE_CALL = """        if (__builtin_expect(nxlong >= BUSTER_WF_INTERN_BLK || (blk_end == seg_end && nxlong != 0u), 0))
        {
            eng->stats.total_idents += nxlong;
            for (uint32_t b = 0u; b < nxlong; b += 64u)
            {
                const uint32_t bcnt = (b + 64u < nxlong) ? 64u : (nxlong - b);
                wf_intern_batch_t1l(eng, long_seg, tile->intern_xlong_idxs + b, bcnt);
            }
            nxlong = 0u;
        }
        blk_start = blk_end;
    }
    if (__builtin_expect(nxlong != 0u, 0))
    {
        eng->stats.total_idents += nxlong;
        for (uint32_t b = 0u; b < nxlong; b += 64u)
        {
            const uint32_t bcnt = (b + 64u < nxlong) ? 64u : (nxlong - b);
            wf_intern_batch_t1l(eng, long_seg, tile->intern_xlong_idxs + b, bcnt);
        }
    }"""

NEW_TILE_CALL_WHOLE = """        if (__builtin_expect(nxlong >= BUSTER_WF_INTERN_BLK || (blk_end == seg_end && nxlong != 0u), 0))
        {
            eng->stats.total_idents += nxlong;
            wf_intern_batch_t1l(eng, long_seg, tile->intern_xlong_idxs, nxlong);
            nxlong = 0u;
        }
        blk_start = blk_end;
    }
    if (__builtin_expect(nxlong != 0u, 0))
    {
        eng->stats.total_idents += nxlong;
        wf_intern_batch_t1l(eng, long_seg, tile->intern_xlong_idxs, nxlong);
    }"""


def make_miss_helper(is_2way):
    if not is_2way:
        install = """        const uint8_t sk = wf_t1_store_kind(eng, d, kd);
        const uint64_t dk_g = (uint64_t)d | ((uint64_t)sk << 32) | ((uint64_t)eng->t1_gen << 48);
        const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk_g, _mm512_set1_epi64((long long)dk_g));
        _mm512_store_si512((void*)(eng->t1_long + (h & eng->t1l_mask)), entry);
        cache_dk = dk;"""
    else:
        install = """        const uint8_t sk = wf_t1_store_kind(eng, d, kd);
        const uint64_t dk_g = (uint64_t)d | ((uint64_t)sk << 32) | ((uint64_t)eng->t1_gen << 48);
        const __m512i entry = _mm512_mask_blend_epi64((__mmask8)0x80, vk_g, _mm512_set1_epi64((long long)dk_g));
        WfT1LongEntry* const el0 = eng->t1_long + ((h & eng->t1l_mask) << 1);
        const __m512i v0 = _mm512_load_si512((const void*)el0);
        _mm512_store_si512((void*)(el0 + 1u), v0);
        _mm512_store_si512((void*)el0, entry);
        cache_dk = dk;"""
    return f"""BUSTER_WF_WARM_FE
static __attribute__((noinline)) uint64_t wf_intern_t1l_miss_cold(
    WfEngine* restrict eng, uint32_t seg_base, uint32_t idx, uint32_t o, uint32_t l, uint32_t h, __m512i vk_g)
{{
    WfTile* const restrict tile = eng->tile;
    const uint64_t dk = wf_intern_l2(eng, eng->src + o, l, h, 1u);
    const uint32_t d = (uint32_t)dk;
    const uint8_t kd = (uint8_t)(dk >> 32);
    tile->data[seg_base + idx] = d;
    tile->kind[seg_base + idx] = kd;
    uint64_t cache_dk = 0u;
    if (__builtin_expect(wf_id_needs_dyn_line(eng, d, kd), 0))
    {{
        wf_tile_record_dyn_line_cold(eng, seg_base + idx, o);
    }}
    else if (__builtin_expect(l <= 56u, 1))
    {{
{install}
    }}
    return cache_dk;
}}

BUSTER_WF_WARM_FE
static __attribute__((noinline)) void wf_intern_gt56_cold(
    WfEngine* restrict eng, uint32_t seg_base, uint32_t idx, uint32_t o, uint32_t l)
{{
    const uint32_t h = wf_hash_long(eng->src + o, l);
    const uint64_t dk = wf_intern_l2(eng, eng->src + o, l, h, 1u);
    const uint32_t d = (uint32_t)dk;
    const uint8_t kd = (uint8_t)(dk >> 32);
    WfTile* const restrict tile = eng->tile;
    tile->data[seg_base + idx] = d;
    tile->kind[seg_base + idx] = kd;
    if (__builtin_expect(wf_id_needs_dyn_line(eng, d, kd), 0))
    {{
        wf_tile_record_dyn_line_cold(eng, seg_base + idx, o);
    }}
}}
"""


def make_1pass_mru(mru_n, is_2way):
    assert mru_n in (4, 8)
    helper = make_miss_helper(is_2way)
    if mru_n == 4:
        mru_decls = """    __m512i mk0 = _mm512_setzero_si512();
    __m512i mk1 = _mm512_setzero_si512();
    __m512i mk2 = _mm512_setzero_si512();
    __m512i mk3 = _mm512_setzero_si512();
    uint64_t md0 = 0u;
    uint64_t md1 = 0u;
    uint64_t md2 = 0u;
    uint64_t md3 = 0u;"""
        mru_check = """            const bool h0 = _mm512_test_epi64_mask(_mm512_xor_si512(mk0, vk_g), vmask56_gen) == 0;
            const bool h1 = _mm512_test_epi64_mask(_mm512_xor_si512(mk1, vk_g), vmask56_gen) == 0;
            const bool h2 = _mm512_test_epi64_mask(_mm512_xor_si512(mk2, vk_g), vmask56_gen) == 0;
            const bool h3 = _mm512_test_epi64_mask(_mm512_xor_si512(mk3, vk_g), vmask56_gen) == 0;
            if (h0 || h1 || h2 || h3)
            {
                const uint64_t mdk = h0 ? md0 : (h1 ? md1 : (h2 ? md2 : md3));
                datas[idx] = (uint32_t)mdk;
                kinds[idx] = (uint8_t)(mdk >> 32);
                hits += 1u;
            }"""
        mru_push = """                    mk3 = mk2; md3 = md2;
                    mk2 = mk1; md2 = md1;
                    mk1 = mk0; md1 = md0;
                    mk0 = vk_g; md0 = got_dk;"""
    else:
        mru_decls = """    __m512i mk0 = _mm512_setzero_si512();
    __m512i mk1 = _mm512_setzero_si512();
    __m512i mk2 = _mm512_setzero_si512();
    __m512i mk3 = _mm512_setzero_si512();
    __m512i mk4 = _mm512_setzero_si512();
    __m512i mk5 = _mm512_setzero_si512();
    __m512i mk6 = _mm512_setzero_si512();
    __m512i mk7 = _mm512_setzero_si512();
    uint64_t md0 = 0u, md1 = 0u, md2 = 0u, md3 = 0u;
    uint64_t md4 = 0u, md5 = 0u, md6 = 0u, md7 = 0u;"""
        mru_check = """            const uint32_t h0 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk0, vk_g), vmask56_gen) == 0);
            const uint32_t h1 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk1, vk_g), vmask56_gen) == 0);
            const uint32_t h2 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk2, vk_g), vmask56_gen) == 0);
            const uint32_t h3 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk3, vk_g), vmask56_gen) == 0);
            const uint32_t h4 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk4, vk_g), vmask56_gen) == 0);
            const uint32_t h5 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk5, vk_g), vmask56_gen) == 0);
            const uint32_t h6 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk6, vk_g), vmask56_gen) == 0);
            const uint32_t h7 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk7, vk_g), vmask56_gen) == 0);
            if ((h0 | h1 | h2 | h3 | h4 | h5 | h6 | h7) != 0u)
            {
                const uint64_t mdk =
                    (md0 & (0ULL - (uint64_t)h0)) | (md1 & (0ULL - (uint64_t)h1)) |
                    (md2 & (0ULL - (uint64_t)h2)) | (md3 & (0ULL - (uint64_t)h3)) |
                    (md4 & (0ULL - (uint64_t)h4)) | (md5 & (0ULL - (uint64_t)h5)) |
                    (md6 & (0ULL - (uint64_t)h6)) | (md7 & (0ULL - (uint64_t)h7));
                datas[idx] = (uint32_t)mdk;
                kinds[idx] = (uint8_t)(mdk >> 32);
                hits += 1u;
            }"""
        mru_push = """                    mk7 = mk6; md7 = md6;
                    mk6 = mk5; md6 = md5;
                    mk5 = mk4; md5 = md4;
                    mk4 = mk3; md4 = md3;
                    mk3 = mk2; md3 = md2;
                    mk2 = mk1; md2 = md1;
                    mk1 = mk0; md1 = md0;
                    mk0 = vk_g; md0 = got_dk;"""

    if not is_2way:
        probe = f"""                const WfT1LongEntry* const el = t1l + (h & t1l_mask);
                const __m512i ve = _mm512_load_si512((const void*)el);
                uint64_t got_dk;
                if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk_g), vmask56_gen) == 0, 1))
                {{
                    got_dk = (uint64_t)el->data | ((uint64_t)el->kind << 32);
                    datas[idx] = (uint32_t)got_dk;
                    kinds[idx] = (uint8_t)(got_dk >> 32);
                    hits += 1u;
                }}
                else
                {{
                    got_dk = wf_intern_t1l_miss_cold(eng, seg_base, idx, o, l, h, vk_g);
                }}
                if (__builtin_expect(got_dk != 0u, 1))
                {{
{mru_push}
                }}"""
    else:
        probe = f"""                const WfT1LongEntry* const el0 = t1l + ((h & t1l_mask) << 1);
                const __m512i ve0 = _mm512_load_si512((const void*)el0);
                uint64_t got_dk;
                if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(ve0, vk_g), vmask56_gen) == 0, 1))
                {{
                    got_dk = (uint64_t)el0->data | ((uint64_t)el0->kind << 32);
                    datas[idx] = (uint32_t)got_dk;
                    kinds[idx] = (uint8_t)(got_dk >> 32);
                    hits += 1u;
                }}
                else if (_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)(el0 + 1u)), vk_g), vmask56_gen) == 0)
                {{
                    got_dk = (uint64_t)el0[1].data | ((uint64_t)el0[1].kind << 32);
                    datas[idx] = (uint32_t)got_dk;
                    kinds[idx] = (uint8_t)(got_dk >> 32);
                    hits += 1u;
                }}
                else
                {{
                    got_dk = wf_intern_t1l_miss_cold(eng, seg_base, idx, o, l, h, vk_g);
                }}
                if (__builtin_expect(got_dk != 0u, 1))
                {{
{mru_push}
                }}"""

    return f"""{helper}
// Dedicated 512-bit ZMM Tier-1L batch interner for >24B identifiers (1-pass + {mru_n}-entry register FIFO).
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
    const __m512i vgen512 = _mm512_set1_epi64((long long)gen_hi);
{mru_decls}
    uint32_t hits = 0u;

    for (uint32_t j = 0u; j < nm; j += 1u)
    {{
        const uint32_t idx = idxs[j];
        const uint32_t l = lens[idx];
        const uint32_t o = datas[idx];
        if (__builtin_expect(l <= 56u, 1))
        {{
            const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
            const __m512i vk_g = _mm512_mask_blend_epi64((__mmask8)0x80, vk, vgen512);
{mru_check}
            else
            {{
                const uint32_t h = wf_t1l_hash_zmm(vk);
{probe}
            }}
        }}
        else
        {{
            wf_intern_gt56_cold(eng, seg_base, idx, o, l);
        }}
    }}
    eng->stats.l1_hits += hits;
}}"""


def make_ring_mru(ring_n, mru_n, is_2way):
    """Compact L1D prefetch mini-batch of ring_n slots (filtered by in-register mru_n FIFO) + immediate miss install."""
    assert mru_n in (4, 8)
    helper = make_miss_helper(is_2way)
    if mru_n == 4:
        mru_decls = """    __m512i mk0 = _mm512_setzero_si512();
    __m512i mk1 = _mm512_setzero_si512();
    __m512i mk2 = _mm512_setzero_si512();
    __m512i mk3 = _mm512_setzero_si512();
    uint64_t md0 = 0u, md1 = 0u, md2 = 0u, md3 = 0u;"""
        mru_check = """                const bool h0 = _mm512_test_epi64_mask(_mm512_xor_si512(mk0, vk_g), vmask56_gen) == 0;
                const bool h1 = _mm512_test_epi64_mask(_mm512_xor_si512(mk1, vk_g), vmask56_gen) == 0;
                const bool h2 = _mm512_test_epi64_mask(_mm512_xor_si512(mk2, vk_g), vmask56_gen) == 0;
                const bool h3 = _mm512_test_epi64_mask(_mm512_xor_si512(mk3, vk_g), vmask56_gen) == 0;
                if (h0 || h1 || h2 || h3)
                {
                    const uint64_t mdk = h0 ? md0 : (h1 ? md1 : (h2 ? md2 : md3));
                    datas[idx] = (uint32_t)mdk;
                    kinds[idx] = (uint8_t)(mdk >> 32);
                    hits += 1u;
                }"""
        mru_push = """                mk3 = mk2; md3 = md2;
                mk2 = mk1; md2 = md1;
                mk1 = mk0; md1 = md0;
                mk0 = rvk; md0 = got_dk;"""
    else:
        mru_decls = """    __m512i mk0 = _mm512_setzero_si512();
    __m512i mk1 = _mm512_setzero_si512();
    __m512i mk2 = _mm512_setzero_si512();
    __m512i mk3 = _mm512_setzero_si512();
    __m512i mk4 = _mm512_setzero_si512();
    __m512i mk5 = _mm512_setzero_si512();
    __m512i mk6 = _mm512_setzero_si512();
    __m512i mk7 = _mm512_setzero_si512();
    uint64_t md0 = 0u, md1 = 0u, md2 = 0u, md3 = 0u;
    uint64_t md4 = 0u, md5 = 0u, md6 = 0u, md7 = 0u;"""
        mru_check = """                const uint32_t h0 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk0, vk_g), vmask56_gen) == 0);
                const uint32_t h1 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk1, vk_g), vmask56_gen) == 0);
                const uint32_t h2 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk2, vk_g), vmask56_gen) == 0);
                const uint32_t h3 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk3, vk_g), vmask56_gen) == 0);
                const uint32_t h4 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk4, vk_g), vmask56_gen) == 0);
                const uint32_t h5 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk5, vk_g), vmask56_gen) == 0);
                const uint32_t h6 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk6, vk_g), vmask56_gen) == 0);
                const uint32_t h7 = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(mk7, vk_g), vmask56_gen) == 0);
                if ((h0 | h1 | h2 | h3 | h4 | h5 | h6 | h7) != 0u)
                {
                    const uint64_t mdk =
                        (md0 & (0ULL - (uint64_t)h0)) | (md1 & (0ULL - (uint64_t)h1)) |
                        (md2 & (0ULL - (uint64_t)h2)) | (md3 & (0ULL - (uint64_t)h3)) |
                        (md4 & (0ULL - (uint64_t)h4)) | (md5 & (0ULL - (uint64_t)h5)) |
                        (md6 & (0ULL - (uint64_t)h6)) | (md7 & (0ULL - (uint64_t)h7));
                    datas[idx] = (uint32_t)mdk;
                    kinds[idx] = (uint8_t)(mdk >> 32);
                    hits += 1u;
                }"""
        mru_push = """                mk7 = mk6; md7 = md6;
                mk6 = mk5; md6 = md5;
                mk5 = mk4; md5 = md4;
                mk4 = mk3; md4 = md3;
                mk3 = mk2; md3 = md2;
                mk2 = mk1; md2 = md1;
                mk1 = mk0; md1 = md0;
                mk0 = rvk; md0 = got_dk;"""

    if not is_2way:
        pf = "__builtin_prefetch(t1l + (h & t1l_mask), 0, 3);"
        probe = """            const WfT1LongEntry* const el = t1l + (rh & t1l_mask);
            const __m512i ve = _mm512_load_si512((const void*)el);
            uint64_t got_dk;
            if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(ve, rvk), vmask56_gen) == 0, 1))
            {
                got_dk = (uint64_t)el->data | ((uint64_t)el->kind << 32);
                datas[ridx] = (uint32_t)got_dk;
                kinds[ridx] = (uint8_t)(got_dk >> 32);
                hits += 1u;
            }
            else
            {
                got_dk = wf_intern_t1l_miss_cold(eng, seg_base, ridx, ro, rl, rh, rvk);
            }"""
    else:
        pf = "__builtin_prefetch(t1l + ((h & t1l_mask) << 1), 0, 3);"
        probe = """            const WfT1LongEntry* const el0 = t1l + ((rh & t1l_mask) << 1);
            const __m512i ve0 = _mm512_load_si512((const void*)el0);
            uint64_t got_dk;
            if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(ve0, rvk), vmask56_gen) == 0, 1))
            {
                got_dk = (uint64_t)el0->data | ((uint64_t)el0->kind << 32);
                datas[ridx] = (uint32_t)got_dk;
                kinds[ridx] = (uint8_t)(got_dk >> 32);
                hits += 1u;
            }
            else if (_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)(el0 + 1u)), rvk), vmask56_gen) == 0)
            {
                got_dk = (uint64_t)el0[1].data | ((uint64_t)el0[1].kind << 32);
                datas[ridx] = (uint32_t)got_dk;
                kinds[ridx] = (uint8_t)(got_dk >> 32);
                hits += 1u;
            }
            else
            {
                got_dk = wf_intern_t1l_miss_cold(eng, seg_base, ridx, ro, rl, rh, rvk);
            }"""

    return f"""{helper}
// Dedicated 512-bit ZMM Tier-1L batch interner (compact {ring_n}-slot L1D prefetch ring + {mru_n}-entry register FIFO).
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
    const __m512i vgen512 = _mm512_set1_epi64((long long)gen_hi);
{mru_decls}
    __m512i ring_vk[{ring_n}u] __attribute__((aligned(64)));
    uint32_t ring_hash[{ring_n}u];
    uint32_t ring_off[{ring_n}u];
    uint16_t ring_idx[{ring_n}u];
    uint8_t ring_len[{ring_n}u];
    uint32_t hits = 0u;

    uint32_t j = 0u;
    while (j < nm)
    {{
        uint32_t rn = 0u;
        while (j < nm && rn < {ring_n}u)
        {{
            const uint32_t idx = idxs[j];
            const uint32_t l = lens[idx];
            const uint32_t o = datas[idx];
            j += 1u;
            if (__builtin_expect(l <= 56u, 1))
            {{
                const __m512i vk = _mm512_maskz_mov_epi8((__mmask64)((UINT64_C(1) << l) - 1u), _mm512_loadu_si512((const void*)(src + o)));
                const __m512i vk_g = _mm512_mask_blend_epi64((__mmask8)0x80, vk, vgen512);
{mru_check}
                else
                {{
                    const uint32_t h = wf_t1l_hash_zmm(vk);
                    {pf}
                    ring_vk[rn] = vk_g;
                    ring_hash[rn] = h;
                    ring_off[rn] = o;
                    ring_idx[rn] = (uint16_t)idx;
                    ring_len[rn] = (uint8_t)l;
                    rn += 1u;
                }}
            }}
            else
            {{
                wf_intern_gt56_cold(eng, seg_base, idx, o, l);
            }}
        }}
        for (uint32_t r = 0u; r < rn; r += 1u)
        {{
            const uint32_t ridx = ring_idx[r];
            const uint32_t rh = ring_hash[r];
            const uint32_t ro = ring_off[r];
            const uint32_t rl = ring_len[r];
            const __m512i rvk = ring_vk[r];
{probe}
            if (__builtin_expect(got_dk != 0u, 1))
            {{
{mru_push}
            }}
        }}
    }}
    eng->stats.l1_hits += hits;
}}"""


def build_variant(src_repo, dst_repo, name):
    if os.path.exists(dst_repo):
        shutil.rmtree(dst_repo)
    shutil.copytree(src_repo, dst_repo)
    comp = os.path.join(dst_repo, "src/buster/compiler")

    if name == "v0_oob_fix":
        replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
    elif name == "v1_1w_1p_mru4":
        replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_1pass_mru(4, False))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    elif name == "v2_1w_1p_mru8":
        replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_1pass_mru(8, False))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    elif name == "v3_1w_r8_mru8":
        replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_ring_mru(8, 8, False))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    elif name == "v4_2w_1p_mru8":
        apply_2way_infra(comp)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_1pass_mru(8, True))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    elif name == "v5_2w_r8_mru8":
        apply_2way_infra(comp)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_ring_mru(8, 8, True))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    elif name == "v6_1w_r8_mru4":
        replace_once(os.path.join(comp, "c_wavefront_pp.c"), PP_ZMM56_OLD, PP_ZMM56_1WAY)
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_BATCH_T1L, make_ring_mru(8, 4, False))
        replace_once(os.path.join(comp, "c_wavefront_intern.c"), OLD_TILE_CALL, NEW_TILE_CALL_WHOLE)
    else:
        raise ValueError(name)


def main():
    base_dir = sys.argv[1]
    src_repo = os.path.join(base_dir, "repo")
    ab_dir = os.path.join(base_dir, "ab")
    os.makedirs(ab_dir, exist_ok=True)
    variants = ["v0_oob_fix", "v1_1w_1p_mru4", "v2_1w_1p_mru8", "v3_1w_r8_mru8", "v4_2w_1p_mru8", "v5_2w_r8_mru8", "v6_1w_r8_mru4"]
    for v in variants:
        build_variant(src_repo, os.path.join(ab_dir, v), v)
        print(f"Built variant tree: {v}")


if __name__ == "__main__":
    main()
