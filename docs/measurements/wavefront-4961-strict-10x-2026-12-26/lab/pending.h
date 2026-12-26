// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Keep a declaration's authoritative spelling in the file, with a
// sixteen-byte pending definition until some later consumer needs an interned key.
// Never evict. A full slot merely diverts a new name to the ordinary path.
#ifndef BUSTER_CATALOG_CHECK
#define BUSTER_CATALOG_CHECK 0
#endif

// T1 is open addressed. An empty lane in the initial set proves that no
// subsequent set can own this key. An older matching lane still wins.
// Special names and any occupied predefinition bucket go to full lookup.
static inline bool catalog_new(const WfEngine* e, const uint8_t* spelling, uint32_t len, uint32_t hash)
{
    bool accept;
    if (len <= 8u)
    {
        const WfT1Set8* const sets = e->t1s_sets;
        const WfT1Set8* const slot = &sets[hash >> (32u - e->t1s_shift)];
        const __m256i keys = _mm256_load_si256((const __m256i*)slot->k);
        const uint64_t k = wf_load_key8_src(spelling, len);
        const __m256i data = _mm256_and_si256(keys, _mm256_set1_epi64x(-129LL));
        const uint32_t match = _mm256_cmpeq_epi64_mask(data, _mm256_set1_epi64x((long long)k));
        const uint32_t available = _mm256_cmpeq_epi64_mask(keys, _mm256_setzero_si256());
        accept = available && !match &&
                 k != UINT64_C(0x6d7361) && k != UINT64_C(0x63696d6f74415f);
    }
    else
    {
        const WfT1Set* const slot = e->t1_sets + (hash & e->t1_mask);
        const __m256i key = wf_load_key24_src(spelling, len);
        const __m256i entry = _mm256_insert_epi64(key, (long long)((uint64_t)e->t1_gen << 48), 3);
        const __m512i diff = _mm512_xor_si512(_mm512_load_si512(slot), _mm512_broadcast_i64x4(entry));
        const uint32_t d = _mm512_test_epi64_mask(diff, _mm512_load_si512(wf_def_mask24_gen15_arr));
        accept = (d & 0x88u) && (d & 0xf0u) && (d & 0x0fu);
    }
#ifndef BUSTER_WF_NO_BAKED_PREDEFS
    if (e->id_lazy_mode == 1u)
    {
        accept &= wf_baked_id_ht[hash & 1023u] == 0u;
    }
#endif
    return accept;
}

// Header streaks contain at most 64 source bytes per definition.
// W0 = reserved name and macro ordinals. W1 = name offset.
// W2 = payload. W3 = pending flag, hash check, body length, form,
// name length. The hash is only a negative filter.
BUSTER_WF_PRESERVE_FE_COLD
static void pending_publish(WfEngine* e, uint32_t* row, uint32_t hash)
{
    const uint32_t tag = row[3];
    const uint32_t id = row[0] & 65535u;
    const uint32_t mid = row[0] >> 16;
    const uint32_t len = tag & 31u;
    const uint32_t kind = (tag >> 5) & 7u;
    const uint32_t b = (tag >> 8) & 255u;
    row[3] = tag & 0x7fffffffu;
    e->ident_str_off[id] = BUSTER_WF_IDENT_SRC_BIT | row[1];
    e->ident_str_len[id] = (uint16_t)len;
    e->macro_of_ident[id] = (uint16_t)mid;
    e->macro_ident_id[mid] = id;
    const uint32_t hwm = e->snap_mac_hwm > e->pre_hwm_macro ? e->snap_mac_hwm : e->pre_hwm_macro;
    wf_def_commit_macro(e, id, hash, e->src + row[1], len, kind, row[2], b, hwm, false);
}

BUSTER_WF_WARM_FE
static void pending_define(WfEngine* e, uint32_t off, uint64_t h64, uint32_t a, uint64_t meta)
{
    const uint32_t len = (uint32_t)meta;
    const uint32_t hash = (uint32_t)h64;
    const uint32_t h = len <= 8u ? hash : wf_h64_to_l2(h64);
    const uint32_t bucket = hash & 1023u;
    uint32_t* const row = e->catalog[bucket];
    const uint32_t id = e->ident_count + 1u;
    const uint32_t mid = e->macro_count + 1u;
    const uint8_t* const spelling = e->src + off;
    const bool direct = len && len <= 24u && id < e->ident_cap && id <= 65535u &&
                        mid < e->macro_cap && mid <= 65535u && !(meta >> 48) &&
                        e->id_lazy_mode != 2u && e->pp_predefs_seeded &&
                        e->pre_pool == NULL && e->hdr_pool == NULL &&
                        !e->batch_mode && !e->batch_ident_persist && !e->pipe_mode &&
                        off < e->cur_src_end && off < BUSTER_WF_IDENT_SRC_BIT;
#if BUSTER_CATALOG_COUNT
    ++work.considered;
    work.possible += direct;
    work.occupied += direct && row[0] != 0u;
#endif
    if (direct && !row[0] && catalog_new(e, spelling, len, hash))
    {
#if BUSTER_CATALOG_CHECK
        const uint32_t old = len <= 8u ?
            wf_t1s_lookup_ro(e, wf_load_key8_src(spelling, len), spelling, len, hash) :
            wf_t1_lookup_ro(e, wf_load_key24_src(spelling, len), spelling, len, h64);
        if (old || e->macro_of_ident[id])
        {
            __builtin_trap();
        }
#endif
        const uint32_t kind = (uint32_t)(meta >> 32) & 255u;
        const uint32_t b = (uint32_t)(meta >> 40);
        const uint32_t tag = 0x80000000u | (h & 0x7fff0000u) | (b << 8) | (kind << 5) | len;
        const __m128i decl = _mm_set_epi32((int)tag, (int)a, (int)off, (int)(id | (mid << 16)));
        _mm_store_si128((__m128i*)row, decl);
        e->catalog_active = true;
        if (!e->id_lazy_mode)
        {
            e->id_lazy_mode = 3u;
        }
        // No ID escapes without publication. Bloom is consulted before
        // spelling lookup and must already see the pending definition.
        e->defined_bloom[wf_bloom_word(h)] |= wf_bloom_mask(h);
        e->ident_count = id;
        e->macro_count = mid;
        e->has_macros = true;
        e->has_defines = true;
#if BUSTER_CATALOG_COUNT
        ++work.accepted;
        work.narrow += len <= 8u;
#endif
    }
    else
    {
        wf_register_define_prehashed(e, spelling, h64, a, meta);
    }
}
