#!/usr/bin/env python3
"""Create probe_repo/ from repo/ with read-only #5322 Step 0 T1L census hooks."""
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


def main():
    base_dir = sys.argv[1]
    src_repo = os.path.join(base_dir, "repo")
    dst_repo = os.path.join(base_dir, "probe_repo")
    probe_h = os.path.join(base_dir, "probe_5322.h")
    if os.path.exists(dst_repo):
        shutil.rmtree(dst_repo)
    shutil.copytree(src_repo, dst_repo)
    shutil.copy2(probe_h, os.path.join(dst_repo, "src/buster/compiler/probe_5322.h"))

    comp = os.path.join(dst_repo, "src/buster/compiler")

    # 1. Include probe_5322.h in c_wavefront_intern.c right after wf_id_needs_dyn_line / before wf_t1l_evict_zmm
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
        """#ifdef BUSTER_WF_CENSUS_5322
#include "probe_5322.h"
#endif

static inline __attribute__((always_inline)) void wf_t1l_evict_zmm(WfEngine* eng, uint32_t hash)
{
#ifdef BUSTER_WF_CENSUS_5322
    p5322_on_t1l_evict(eng, hash);
#endif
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
#ifdef BUSTER_WF_CENSUS_5322
    p5322_on_t1l_install_ext(eng, hash, data);
#endif
}""",
    )

    # 2. Hook bloom-hit T1L lookups (c_wavefront_intern.c:1589 and 1675)
    replace_once(
        os.path.join(comp, "c_wavefront_intern.c"),
        """                    if (__builtin_expect(_mm512_test_epi64_mask(diff, mask) == 0u, 1))
                    {
                        result = el0->data;
                    }
                    else
                    {
                        result = wf_lookup_ident_ro_hash(eng, name, name_len, hash);
                    }
                }
            }
            else
            {
                const uint32_t hash = wf_hash_long(name, name_len);
                *out_hash = hash;
                const uint64_t bm = wf_bloom_mask(hash);
                if (__builtin_expect((eng->defined_bloom[wf_bloom_word(hash)] & bm) != bm, 1))
                {
                    result = 0u;
                }
                else
                {
                    result = wf_lookup_ident_ro_hash(eng, name, name_len, hash);
                }
            }
        }
    }
    return result;
}

static inline __attribute__((always_inline)) uint32_t wf_lookup_ident_bloom_hit(""",
        """#ifdef BUSTER_WF_CENSUS_5322
                    g_p5322.bloom_t1l_calls += 1u;
#endif
                    if (__builtin_expect(_mm512_test_epi64_mask(diff, mask) == 0u, 1))
                    {
#ifdef BUSTER_WF_CENSUS_5322
                        g_p5322.bloom_t1l_hits += 1u;
#endif
                        result = el0->data;
                    }
                    else
                    {
                        result = wf_lookup_ident_ro_hash(eng, name, name_len, hash);
                    }
                }
            }
            else
            {
                const uint32_t hash = wf_hash_long(name, name_len);
                *out_hash = hash;
                const uint64_t bm = wf_bloom_mask(hash);
                if (__builtin_expect((eng->defined_bloom[wf_bloom_word(hash)] & bm) != bm, 1))
                {
                    result = 0u;
                }
                else
                {
                    result = wf_lookup_ident_ro_hash(eng, name, name_len, hash);
                }
            }
        }
    }
    return result;
}

static inline __attribute__((always_inline)) uint32_t wf_lookup_ident_bloom_hit(""",
    )

    replace_once(
        os.path.join(comp, "c_wavefront_intern.c"),
        """                    if (__builtin_expect(_mm512_test_epi64_mask(diff, mask) == 0u, 1))
                    {
                        result = el0->data;
                    }
                    else
                    {
                        result = wf_lookup_ident_ro_hash(eng, name, name_len, hash);
                    }
                }
            }
            else
            {
                const uint32_t hash = wf_hash_long(name, name_len);
                *out_hash = hash;
                const uint64_t bm = wf_bloom_mask(hash);
                if (__builtin_expect((eng->defined_bloom[wf_bloom_word(hash)] & bm) != bm, 1))
                {
                    result = 0u;
                }
                else
                {
                    result = wf_lookup_ident_ro_hash(eng, name, name_len, hash);
                }
            }
        }
    }
    return result;
}

static inline uint32_t wf_pre_name_hash(""",
        """#ifdef BUSTER_WF_CENSUS_5322
                    g_p5322.bloom_t1l_calls += 1u;
#endif
                    if (__builtin_expect(_mm512_test_epi64_mask(diff, mask) == 0u, 1))
                    {
#ifdef BUSTER_WF_CENSUS_5322
                        g_p5322.bloom_t1l_hits += 1u;
#endif
                        result = el0->data;
                    }
                    else
                    {
                        result = wf_lookup_ident_ro_hash(eng, name, name_len, hash);
                    }
                }
            }
            else
            {
                const uint32_t hash = wf_hash_long(name, name_len);
                *out_hash = hash;
                const uint64_t bm = wf_bloom_mask(hash);
                if (__builtin_expect((eng->defined_bloom[wf_bloom_word(hash)] & bm) != bm, 1))
                {
                    result = 0u;
                }
                else
                {
                    result = wf_lookup_ident_ro_hash(eng, name, name_len, hash);
                }
            }
        }
    }
    return result;
}

static inline uint32_t wf_pre_name_hash(""",
    )

    # 3. Hook T1S, T1M, T1L batches and wf_intern_tile in c_wavefront_intern.c
    replace_once(
        os.path.join(comp, "c_wavefront_intern.c"),
        """    ctx.eng->stats.l1_hits += (ctx.count - ctx.total_misses);
}""",
        """    ctx.eng->stats.l1_hits += (ctx.count - ctx.total_misses);
#ifdef BUSTER_WF_CENSUS_5322
    p5322_record_t1s_batch(datas, idxs, count, ctx.total_misses);
#endif
}""",
    )

    replace_once(
        os.path.join(comp, "c_wavefront_intern.c"),
        """    eng->stats.l1_hits += (count - mctx.total_misses);
}""",
        """    eng->stats.l1_hits += (count - mctx.total_misses);
#ifdef BUSTER_WF_CENSUS_5322
    p5322_record_t1m_batch(datas, idxs, count, mctx.total_misses);
#endif
}""",
    )

    replace_once(
        os.path.join(comp, "c_wavefront_intern.c"),
        """    uint32_t nl2 = 0u;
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
}""",
        """#ifdef BUSTER_WF_CENSUS_5322
    uint8_t p5322_dm_missed[64];
#endif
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
#ifdef BUSTER_WF_CENSUS_5322
        p5322_dm_missed[j] = (uint8_t)miss;
#endif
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
#ifdef BUSTER_WF_CENSUS_5322
    p5322_record_t1l_batch(eng, datas, kinds, lens, idxs, nm, m_key512, m_hash, p5322_dm_missed);
#endif
}""",
    )

    replace_once(
        os.path.join(comp, "c_wavefront_intern.c"),
        """    uint32_t nxlong = 0u;
    uint32_t long_seg = start_count & ~0xffffu;""",
        """#ifdef BUSTER_WF_CENSUS_5322
    p5322_begin_tile();
#endif
    uint32_t nxlong = 0u;
    uint32_t long_seg = start_count & ~0xffffu;""",
    )

    # 4. Hook wf_pp_intern_baked_zmm56 and its 3 callers in c_wavefront_pp.c
    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """static __attribute__((noinline)) uint64_t wf_pp_intern_baked_zmm56(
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
}""",
        """static __attribute__((noinline)) uint64_t wf_pp_intern_baked_zmm56(
    WfEngine* eng, __m512i vk, uint32_t len)
{
    const uint32_t hash = wf_t1l_hash_zmm(vk);
    const uint32_t sl0 = (hash & eng->t1l_mask) << 1;
    WfT1LongEntry* const el0 = eng->t1_long + sl0;
    const __m512i vk_g = _mm512_mask_blend_epi64((__mmask8)0x80, vk, _mm512_set1_epi64((long long)((uint64_t)eng->t1_gen << 48)));
    const __m512i vm = _mm512_setr_epi64(-1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
#ifdef BUSTER_WF_CENSUS_5322
    g_p5322.pp_zmm56_calls += 1u;
    if (sl0 >= (eng->t1l_mask + 1u)) g_p5322.pp_zmm56_oob_calls += 1u;
    else g_p5322.pp_zmm56_inbounds_calls += 1u;
    {
        const WfT1LongEntry* const e1 = eng->t1_long + (hash & eng->t1l_mask);
        if (_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)e1), vk_g), vm) == 0)
        {
            g_p5322.pp_zmm56_would_hit_1way += 1u;
        }
    }
#endif
    uint64_t ret;
    if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el0), vk_g), vm) == 0, 1))
    {
#ifdef BUSTER_WF_CENSUS_5322
        g_p5322.pp_zmm56_stock_hit_el0 += 1u;
#endif
        ret = wf_pp_finish_baked(eng, (uint64_t)el0->data | ((uint64_t)el0->kind << 32));
    }
    else if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)(el0 + 1u)), vk_g), vm) == 0, 1))
    {
#ifdef BUSTER_WF_CENSUS_5322
        g_p5322.pp_zmm56_stock_hit_el1 += 1u;
#endif
        ret = wf_pp_finish_baked(eng, (uint64_t)el0[1].data | ((uint64_t)el0[1].kind << 32));
    }
    else
    {
#ifdef BUSTER_WF_CENSUS_5322
        g_p5322.pp_zmm56_stock_miss_l2 += 1u;
#endif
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
}""",
    )

    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """            ret = wf_pp_intern_baked_zmm56(eng, vk, len);""",
        """#ifdef BUSTER_WF_CENSUS_5322
            g_p5322.pp_zmm56_calls_padded += 1u;
#endif
            ret = wf_pp_intern_baked_zmm56(eng, vk, len);""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """            res = wf_pp_intern_baked_zmm56(eng, vk, len);""",
        """#ifdef BUSTER_WF_CENSUS_5322
            g_p5322.pp_zmm56_calls_safe += 1u;
#endif
            res = wf_pp_intern_baked_zmm56(eng, vk, len);""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """                const uint64_t bk = wf_pp_intern_baked_zmm56(eng, vk, tot);""",
        """#ifdef BUSTER_WF_CENSUS_5322
                g_p5322.pp_zmm56_calls_paste += 1u;
#endif
                const uint64_t bk = wf_pp_intern_baked_zmm56(eng, vk, tot);""",
    )

    # 5. Hook t1_long memset in c_wavefront.c:1569
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """            memset(eng->t1_long, 0, (size_t)(eng->t1l_mask + 1u) * sizeof(WfT1LongEntry));
            eng->t1_gen = 1u;""",
        """            memset(eng->t1_long, 0, (size_t)(eng->t1l_mask + 1u) * sizeof(WfT1LongEntry));
            eng->t1_gen = 1u;
#ifdef BUSTER_WF_CENSUS_5322
            p5322_on_t1l_clear_all(eng);
#endif""",
    )

    # 6. Dump census right before _exit(0) in tools/wavefront/wf_cc.c
    replace_once(
        os.path.join(dst_repo, "tools/wavefront/wf_cc.c"),
        """                    if (preamble_stats) wf_pre_pool_report(&eng, stderr);
                    _exit(0);""",
        """                    if (preamble_stats) wf_pre_pool_report(&eng, stderr);
#ifdef BUSTER_WF_CENSUS_5322
                    p5322_dump(&eng);
#endif
                    _exit(0);""",
    )

    print("Successfully created probe_repo with #5322 Step 0 T1L census hooks.")


if __name__ == "__main__":
    main()
