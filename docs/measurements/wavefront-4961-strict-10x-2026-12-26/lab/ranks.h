// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Experiment R. Consume 64-token horizontal slices, with the live masks
// themselves as the queues. No per-name index materialization, prefetch
// queue, number-length bins, long-name drain, or use of the tile as a
// scratchpad. Unknown spellings still commit through the exact tables.
// Every token handed to the preprocessor has the usual final representation.

BUSTER_WF_PRESERVE_WARM_FE
static void rank_medium_miss(WfEngine* eng, uint32_t i, uint32_t off, bool tag)
{
    const uint16_t index = 0u;
    wf_intern_resolve_t1_mask_cold(eng, i, &index, &off, 1u, tag);
}

BUSTER_WF_WARM_FE
static void rank_long(WfEngine* eng, uint32_t base, uint64_t names, bool tag)
{
    WfTile* const tile = eng->tile;
    while (names)
    {
        const uint32_t i = base + (uint32_t)__builtin_ctzll(names);
        names = _blsr_u64(names);
        const uint32_t off = tile->data[i];
        const uint8_t* const p = eng->src + off;
        const uint32_t n = wf_tile_name_length(p, tile->tok_len[i]);
        const uint64_t dk = wf_intern_l2(eng, p, n, wf_hash_long(p, n), 1u);
        const uint32_t id = (uint32_t)dk;
        const uint8_t k = tag ? wf_batch_tag_macro_kind(eng->is_macro_bits, id, (uint8_t)(dk >> 32)) : (uint8_t)(dk >> 32);
        tile->kind[i] = k;
        tile->data[i] = id;
        if (wf_id_needs_dyn_line(eng, id, k))
        {
            wf_tile_record_dyn_line_cold(eng, i, off);
        }
    }
}

BUSTER_WF_WARM_FE
static void rank_numbers(WfEngine* eng, uint32_t base, uint64_t mask)
{
    WfTile* const tile = eng->tile;
    while (mask)
    {
        const uint32_t i = base + (uint32_t)__builtin_ctzll(mask);
        mask = _blsr_u64(mask);
        const uint8_t* const p = eng->src + tile->data[i];
        const uint32_t n = tile->tok_len[i];
        const uint32_t a = p[0] - '0';
        const uint32_t b = p[1] - '0';
        uint32_t val = 0u;
        if (n == 1u)
        {
            tile->data[i] = a;
        }
        else if (n == 2u && a != 0u && b <= 9u)
        {
            tile->data[i] = 10u * a + b;
        }
        else if (a != 0u && wf_parse_int_3p_fast(p, n, &val))
        {
            tile->data[i] = val;
        }
        else
        {
            wf_parse_int_slow_ext(eng, tile, i, p, n);
        }
    }
}

BUSTER_WF_PRESERVE_WARM_FE
static void rank_fixup(WfEngine* eng, uint32_t base, uint64_t joins, bool* hole)
{
    while (joins)
    {
        const uint32_t i = base + (uint32_t)__builtin_ctzll(joins);
        joins = _blsr_u64(joins);
        if (wf_fixup_float_at_cold(eng, eng->tile, i))
        {
            *hole = true;
        }
    }
}

static inline __attribute__((always_inline)) void rank_intern(WfEngine* eng, uint32_t from, bool tag)
{
    WfTile* const tile = eng->tile;
    const uint32_t count = tile->count;
    uint8_t* const kinds = tile->kind;
    const uint8_t* const lens = tile->tok_len;
    uint32_t* const data = tile->data;
    const uint8_t* const src = eng->src;
    const uint64_t* const tag_bits = eng->is_macro_bits;
    const __m512i ident = _mm512_set1_epi8(WF_TOK_IDENT);
    const __m512i integer = _mm512_set1_epi8(WF_TOK_INT);
    const __m512i dot = _mm512_set1_epi8(WF_TOK_DOT);
    const __m512i valmask = _mm512_mask_set1_epi64(_mm512_set1_epi64(-1), 0x88, (long long)UINT64_C(0xffff000000000000));
    const __m512i gen = _mm512_maskz_set1_epi64(0x88, (long long)((uint64_t)eng->t1_gen << 48));
    WfT1sMissCtx ctx = { eng, 0u, 0u, 0u };
    bool hole = false;
    uint32_t total = 0u;
    uint32_t probes = 0u;
    for (uint32_t base = from & ~63u; base < count; base += 64u)
    {
        const unsigned n = count - base;
        const uint64_t keep = _bzhi_u64(UINT64_MAX, n < 64u ? n : 64u) & (base < from ? UINT64_MAX << (from & 63u) : UINT64_MAX);
        __m512i k = _mm512_load_si512(kinds + base);
        uint64_t integers = _mm512_mask_cmpeq_epi8_mask(keep, k, integer);
        const uint64_t dots = _mm512_mask_cmpeq_epi8_mask(keep, k, dot);
        uint64_t joins = (dots & (integers >> 1)) | (integers & (dots >> 1));
        if (BUSTER_UNLIKELY((int64_t)(integers | dots) < 0 && n > 64u))
        {
            const unsigned next = kinds[base + 64u];
            if (((integers >> 63) && next == WF_TOK_DOT) || ((dots >> 63) && next == WF_TOK_INT))
            {
                joins |= UINT64_C(1) << 63u;
            }
        }
        if (BUSTER_UNLIKELY(joins != 0u))
        {
            rank_fixup(eng, base, joins, &hole);
            k = _mm512_load_si512(kinds + base);
            integers = _mm512_mask_cmpeq_epi8_mask(keep, k, integer);
        }
        const uint64_t names = _mm512_mask_cmpeq_epi8_mask(keep, k, ident);
        const __m512i len = _mm512_load_si512(lens + base);
        uint64_t tiny = _mm512_mask_cmple_epu8_mask(names, len, _mm512_set1_epi8(8));
        const uint64_t large = _mm512_mask_cmpgt_epu8_mask(names, len, _mm512_set1_epi8(24));
        uint64_t medium = names ^ tiny ^ large;
        total += (uint32_t)__builtin_popcountll(names);
        probes += (uint32_t)__builtin_popcountll(names ^ large);
        if (BUSTER_UNLIKELY(tile->saw_char))
        {
            const uint64_t ch = _mm512_mask_cmpeq_epi8_mask(keep, k, _mm512_set1_epi8(WF_TOK_CHAR));
            _mm512_mask_storeu_epi8(kinds + base, ch, integer);
        }
        if (integers)
        {
            rank_numbers(eng, base, integers);
        }
        const WfT1Set8* sets = eng->t1s_sets;
        uint32_t shift = 64u - eng->t1s_shift;
#pragma clang loop vectorize(disable) unroll(disable)
        while (tiny)
        {
            const uint32_t i = base + (uint32_t)__builtin_ctzll(tiny);
            tiny = _blsr_u64(tiny);
            const uint32_t off = data[i];
            const uint64_t key = wf_load_key8_src(src + off, lens[i]);
            const uint32_t j = (uint32_t)((key * UINT64_C(0x9e3779b97f4a7c15)) >> shift);
            const WfT1Set8* const st = sets + j;
            const __mmask8 hits = _mm256_cmpeq_epi64_mask(_mm256_load_si256((const __m256i*)st->k), _mm256_set1_epi64x((long long)key));
            if (BUSTER_LIKELY(hits))
            {
                const __m256i row = _mm256_maskz_compress_epi64(hits, _mm256_load_si256((const __m256i*)st->dk));
                const uint64_t dk = (uint64_t)_mm_cvtsi128_si64(_mm256_castsi256_si128(row));
                const uint32_t id = (uint32_t)dk;
                data[i] = id;
                kinds[i] = tag ? wf_batch_tag_macro_kind(tag_bits, id, (uint8_t)(dk >> 32)) : (uint8_t)(dk >> 32);
            }
            else
            {
                wf_intern_t1s_miss_ctx(&ctx, i, off, key, j);
                if (tag && !eng->failed)
                {
                    kinds[i] = wf_batch_tag_macro_kind(tag_bits, data[i], kinds[i]);
                }
                sets = eng->t1s_sets;
                shift = 64u - eng->t1s_shift;
            }
        }
#pragma clang loop vectorize(disable) unroll(disable)
        while (medium)
        {
            const uint32_t i = base + (uint32_t)__builtin_ctzll(medium);
            medium = _blsr_u64(medium);
            const uint32_t off = data[i];
            const __m256i key = wf_load_key24_src(src + off, lens[i]);
            const uint32_t boff = ((uint32_t)wf_t1_hash24_ymm(key) & eng->t1_mask) << 6;
            const uint8_t* const sets24 = (const uint8_t*)eng->t1_sets;
            const __m512i twice = _mm512_broadcast_i64x4(key);
            const uint32_t miss = tag ? wf_t1m_probe1_mac(sets24, boff, twice, gen, valmask, data, kinds, tag_bits, i)
                                      : wf_t1m_probe1(sets24, boff, twice, gen, valmask, data, kinds, i);
            if (BUSTER_UNLIKELY(miss))
            {
                rank_medium_miss(eng, i, off, tag);
            }
        }
        if (BUSTER_UNLIKELY(large))
        {
            rank_long(eng, base, large, tag);
        }
    }
    eng->stats.total_idents += total;
    eng->stats.l1_hits += probes - ctx.total_misses;
    if (BUSTER_UNLIKELY(hole || tile->exp_hole))
    {
        if (tile->exp_hole & 2u)
        {
            wf_number_tails_cold(eng, from);
        }
        tile->exp_hole = 0u;
        wf_compact_skipped_cold(tile, from);
    }
}

BUSTER_WF_WARM_FE
static void rank_tags(WfEngine* eng, uint32_t from)
{
    rank_intern(eng, from, true);
}

BUSTER_WF_HOT_FE
static void wf_intern_tile(WfEngine* eng, uint32_t from)
{
    if (BUSTER_UNLIKELY(eng->batch_ident_persist && eng->has_macros))
    {
        rank_tags(eng, from);
    }
    else
    {
        rank_intern(eng, from, false);
    }
}
