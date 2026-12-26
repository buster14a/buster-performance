// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// L. A run of new definitions forms two dense ordinal ranges, one for
// names, one for macros. Probe in source order. The first existing name,
// overflow, unsupported kind or full set ends the run. Only publish its
// proven prefix. Nothing escapes a run until its columns are complete.
// No prior TU state and no memoized parse of any spelling.

#ifndef BUSTER_LEDGER_COUNT
#define BUSTER_LEDGER_COUNT 0
#endif

static inline void ledger_commit(WfEngine* eng, const uint32_t* off, const uint32_t* a,
                                 const uint32_t* m, const uint32_t* hashes,
                                 uint32_t n, uint32_t id, uint32_t mid)
{
    const __mmask8 live = (__mmask8)((1u << n) - 1u);
    const __m256i ix = _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
    const __m256i meta = _mm256_maskz_loadu_epi32(live, m);
    const __m256i src = _mm256_maskz_loadu_epi32(live, off);
    const __m256i value = _mm256_maskz_loadu_epi32(live, a);
    const __m256i lengths = _mm256_and_si256(meta, _mm256_set1_epi32(255));
    const __m256i ids = _mm256_add_epi32(_mm256_set1_epi32((int)id), ix);
    const __m256i mids = _mm256_add_epi32(_mm256_set1_epi32((int)mid), ix);
    const __m256i offsets = _mm256_or_si256(src, _mm256_set1_epi32((int)BUSTER_WF_IDENT_SRC_BIT));
    _mm256_mask_storeu_epi32(eng->ident_str_off + id, live, offsets);
    _mm256_mask_cvtepi32_storeu_epi16(eng->ident_str_len + id, live, lengths);
    _mm256_mask_cvtepi32_storeu_epi16(eng->macro_of_ident + id, live, mids);
    _mm256_mask_storeu_epi32(eng->macro_ident_id + mid, live, ids);
#ifndef BUSTER_LEDGER_DEFERRED
    _mm256_mask_storeu_epi32(eng->macro_pdep + mid, live, _mm256_setzero_si256());
#endif
    const __m256i old = _mm256_maskz_loadu_epi32(live, eng->ident_mac_ver + id);
    _mm256_mask_storeu_epi32(eng->ident_mac_ver + id, live, _mm256_add_epi32(old, _mm256_set1_epi32(1)));

    const __m256i cls = _mm256_and_si256(_mm256_srli_epi32(meta, 8), _mm256_set1_epi32(255));
    const __mmask8 imm = _mm256_cmpeq_epi32_mask(cls, _mm256_set1_epi32(BUSTER_WF_DEF_KIND_INT));
    const __mmask8 nil = _mm256_cmpeq_epi32_mask(cls, _mm256_set1_epi32(BUSTER_WF_DEF_KIND_EMPTY));
    const __m512i tag = _mm512_set1_epi64(2 | (WF_TOK_INT << 8) | (4 << 16));
    const __m512i fast = _mm512_mask_or_epi64(_mm512_maskz_set1_epi64(nil, 1), imm, tag,
                                               _mm512_slli_epi64(_mm512_cvtepu32_epi64(value), 32));
    _mm512_mask_storeu_epi64(eng->mac_fast_id + id, live, fast);
#ifdef BUSTER_LEDGER_DEFERRED
    // The staging format has already proved that the length fits in
    // sixteen bits. Publish tags and the original high words together.
    const __m256i length_field = _mm256_slli_epi32(_mm256_srli_epi32(meta, 16), 10);
    const __m256i type_field = _mm256_slli_epi32(cls, 8);
    const __m256i marker = _mm256_set1_epi32((int)BUSTER_DEFER_MARK);
    const __m256i desc = _mm256_ternarylogic_epi32(marker, type_field, length_field, 0xfe);
    const __m512i payload = _mm512_slli_epi64(_mm512_cvtepu32_epi64(value), 32);
    _mm256_mask_storeu_epi32(eng->macro_pdep + mid, live, desc);
    _mm512_mask_storeu_epi64(eng->mac_fast + mid, live, _mm512_or_si512(fast, payload));
#else
    _mm512_mask_storeu_epi64(eng->mac_fast + mid, live, fast);
#endif

    const uint64_t bits = (UINT64_C(1) << n) - 1u;
    const unsigned shift = id & 63u;
    if (eng->pp_plan_dep_used)
    {
        const uint64_t deps = eng->pp_plan_dep_bits[id >> 6] & (bits << shift);
        eng->pp_macro_gen += (uint32_t)__builtin_popcountll(deps);
    }
    eng->is_macro_bits[id >> 6] |= bits << shift;
    eng->is_defined_bits[id >> 6] |= bits << shift;
    if (BUSTER_UNLIKELY(shift + n > 64u))
    {
        if (eng->pp_plan_dep_used)
        {
            const uint64_t deps = eng->pp_plan_dep_bits[(id >> 6) + 1u] & (bits >> (64u - shift));
            eng->pp_macro_gen += (uint32_t)__builtin_popcountll(deps);
        }
        eng->is_macro_bits[(id >> 6) + 1u] |= bits >> (64u - shift);
        eng->is_defined_bits[(id >> 6) + 1u] |= bits >> (64u - shift);
    }

    _Static_assert(sizeof(WfMacro) == 48u, "macro ABI");
    for (uint32_t j = 0u; j < n; ++j)
    {
#ifndef BUSTER_LEDGER_DEFERRED
        const uint32_t d = (m[j] >> 8) & 255u;
        uint8_t* const here = (uint8_t*)(eng->macros + mid + j);
        if (d == BUSTER_WF_DEF_KIND_LAZY)
        {
            const uint64_t low = (uint64_t)(id + j) | ((uint64_t)WF_MAC_LAZY << 32);
            _mm_storeu_si128((void*)here, _mm_set_epi64x(0, (long long)low));
            _mm_storeu_si128((void*)(here + 16), _mm_set_epi32(0, (int)(m[j] >> 16), (int)a[j], 0));
            _mm_storeu_si128((void*)(here + 32), _mm_setzero_si128());
        }
        else
        {
            const uint32_t integer = d == BUSTER_WF_DEF_KIND_INT;
            const uint64_t low = (uint64_t)(id + j) | wf_def_mw0_hi[integer];
            const uint64_t high = (uint64_t)a[j] | ((uint64_t)integer << 34);
            _mm_storeu_si128((void*)here, _mm_set_epi64x((long long)high, (long long)low));
            _mm_storeu_si128((void*)(here + 16), _mm_setzero_si128());
            _mm_storeu_si128((void*)(here + 32), _mm_set_epi64x(0, (long long)(int32_t)a[j]));
        }
#endif
        eng->defined_bloom[wf_bloom_word(hashes[j])] |= wf_bloom_mask(hashes[j]);
    }
    eng->ident_count = id + n - 1u;
    eng->macro_count = mid + n - 1u;
    eng->has_macros = true;
    eng->has_defines = true;
}

BUSTER_WF_WARM_FE
static uint32_t ledger_run(WfEngine* eng, const uint64_t* hash, const uint32_t* off,
                           const uint32_t* value, const uint32_t* meta, uint32_t count)
{
    const uint32_t id = eng->ident_count + 1u;
    const uint32_t mid = eng->macro_count + 1u;
    uint32_t n = 0u;
    if (id > eng->snap_id_hwm && id > BUSTER_WF_ASM_KW_ID &&
        mid > eng->snap_mac_hwm && mid > eng->pre_hwm_macro &&
        mid + count <= eng->macro_cap && id + count <= eng->ident_cap &&
        eng->t1_used + count < eng->t1_grow_limit && eng->t1s_used + count < eng->t1s_grow_limit &&
#ifdef BUSTER_LEDGER_DEFERRED
        !eng->pipe_mode && eng->pp_predefs_seeded && !eng->pre_pool &&
#endif
        !eng->hdr_pool && !eng->batch_ident_persist)
    {
        uint32_t hashes[8];
        uint32_t tiny = 0u;
        while (n < count)
        {
            const uint32_t len = meta[n] & 255u;
            const uint32_t kind = (meta[n] >> 8) & 255u;
            const uint32_t address = off[n];
            const uint32_t key = (uint32_t)hash[n];
            const uint8_t* const p = eng->src + address;
            if (BUSTER_UNLIKELY(len < 1u || len > 24u || kind == BUSTER_WF_DEF_KIND_FULL ||
                                address >= BUSTER_WF_IDENT_SRC_BIT ||
                                (eng->id_lazy_mode && wf_lazy_id_lookup_cold(eng, p, len, key))))
            {
                break;
            }
            const uint64_t dk = (uint64_t)(id + n) | ((uint64_t)WF_TOK_MACRO_IDENT << 32) | ((uint64_t)len << 40);
            if (len <= 8u)
            {
                const uint64_t k = wf_load_key8_src(p, len);
                const uint32_t s = key >> (32u - eng->t1s_shift);
                WfT1Set8* const tab = eng->t1s_sets + s;
                const __m256i names = _mm256_load_si256((const void*)tab->k);
                const unsigned empty = _mm256_cmpeq_epi64_mask(names, _mm256_setzero_si256());
                const unsigned hit = _mm256_cmpeq_epi64_mask(_mm256_and_si256(names, _mm256_set1_epi64x(-129)), _mm256_set1_epi64x((long long)k));
                if (!empty || hit || k == UINT64_C(0x6e69616d))
                {
                    break;
                }
                const unsigned w = (unsigned)__builtin_ctz(empty);
                if (w == 0u)
                {
                    if (eng->t1s_dirty_count < 2048u && s <= 65535u)
                    {
                        eng->t1s_dirty_sets[eng->t1s_dirty_count++] = (uint16_t)s;
                    }
                    else
                    {
                        eng->t1s_dirty_count = 2049u;
                    }
                }
                tab->k[w] = k;
                tab->dk[w] = dk;
                hashes[n] = key;
                tiny += 1u;
            }
            else
            {
                const __m256i k = wf_load_key24_src(p, len);
                WfT1Set* const tab = eng->t1_sets + (key & eng->t1_mask);
                const uint64_t gen = (uint64_t)eng->t1_gen << 48;
                const __m512i both = _mm512_broadcast_i64x4(_mm256_insert_epi64(k, (long long)gen, 3));
                const __m512i mask = _mm512_load_si512(wf_def_mask24_gen15_arr);
                const __m512i old = _mm512_load_si512(tab);
                const unsigned mismatch = _mm512_test_epi64_mask(_mm512_xor_si512(old, both), mask);
                if (!(mismatch & 0x88u) || !(mismatch & 15u) || !(mismatch >> 4))
                {
                    break;
                }
                const unsigned w = !(mismatch & 8u);
                _mm256_store_si256((void*)(tab->w + w), _mm256_insert_epi64(k, (long long)(dk | gen), 3));
                hashes[n] = wf_h64_to_l2(hash[n]);
            }
            n += 1u;
        }
        if (n)
        {
            eng->t1s_used += tiny;
            eng->t1_used += n - tiny;
            ledger_commit(eng, off, value, meta, hashes, n, id, mid);
        }
    }
#if BUSTER_LEDGER_COUNT
    work.tries += 1u;
    work.rows += n;
    work.wide += n >= 4u ? n : 0u;
#endif
    return n;
}
