// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// F. One event per active word or punctuator, selected directly from
// 64 source bytes. The event retires in final form. No vector of raw
// offsets or lengths, delimiter compaction, name queues or later
// reinterning. Use the existing symbol dictionary and exact PP consumer.
// Escape before consuming an ambiguous event. No approximate keywords.

#ifndef BUSTER_FEED_RATE
#define BUSTER_FEED_RATE 0
#endif

BUSTER_WF_PRESERVE_WARM_FE
static void feed_wide_name(WfEngine* eng, uint32_t i, uint32_t off, uint32_t len, bool tagged)
{
    WfTile* const tile = eng->tile;
    tile->tok_len[i] = (uint8_t)len;
    if (len <= 24u)
    {
        const uint16_t index = 0u;
        wf_intern_resolve_t1_mask_cold(eng, i, &index, &off, 1u, tagged);
    }
    else
    {
        const uint8_t* const s = eng->src + off;
        const uint64_t dk = wf_intern_l2(eng, s, len, wf_hash_long(s, len), 1u);
        const uint32_t id = (uint32_t)dk;
        const uint8_t kind = tagged ? wf_batch_tag_macro_kind(eng->is_macro_bits, id, (uint8_t)(dk >> 32)) : (uint8_t)(dk >> 32);
        tile->kind[i] = kind;
        tile->data[i] = id;
        if (wf_id_needs_dyn_line(eng, id, kind))
        {
            wf_tile_record_dyn_line_cold(eng, i, off);
        }
    }
}

// Closing delimiter after the opener. Any potential splice and any
// unterminated comment stay in the full scanner, including its diagnostics.
BUSTER_WF_WARM_FE
static uint64_t feed_comment(const uint8_t* src, uint64_t pos, uint64_t end)
{
    uint64_t next = pos;
    for (uint64_t at = pos + 2u; at < end; at += 64u)
    {
        const __m512i v = _mm512_loadu_si512(src + at);
        const uint64_t star = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('*'));
        const uint64_t stop = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('\\'));
        const uint64_t sep = _mm512_mask_cmpeq_epi8_mask(star, _mm512_loadu_si512(src + at + 1u), _mm512_set1_epi8('/'));
        if (stop | sep)
        {
            const unsigned k = (unsigned)__builtin_ctzll(stop | sep);
            if (((sep >> k) & 1u) && at + k + 1u < end)
            {
                next = at + k + 2u;
            }
            break;
        }
    }
    return next;
}

BUSTER_WF_HOT_FE
static __attribute__((noinline)) uint32_t feed_stream(WfEngine* eng, uint32_t from, uint32_t limit, bool* any_macro)
{
    WfTile* const tile = eng->tile;
    const uint8_t* const src = eng->src;
    const uint64_t end = eng->cur_src_end;
    const bool tagged = eng->batch_ident_persist && eng->has_macros;
    uint64_t pos = eng->lex_pos;
    uint32_t i = from;
    uint32_t names = 0u;
    bool macros = false;
    bool escape = false;
    WfT1sMissCtx ctx = { eng, 0u, 0u, 0u };
    const __m512i lo = _mm512_load_si512(wf_ascii_lut_lo);
    const __m512i hi = _mm512_load_si512(wf_ascii_lut_hi);
    const __m512i valmask = _mm512_mask_set1_epi64(_mm512_set1_epi64(-1), 0x88, (long long)UINT64_C(0xffff000000000000));
    const __m512i gen = _mm512_maskz_set1_epi64(0x88, (long long)((uint64_t)eng->t1_gen << 48));
    while (pos < end && i < limit && !escape)
    {
        const uint64_t base = pos;
        const __m512i v = _mm512_loadu_si512(src + pos);
        const __m512i cls = _mm512_or_si512(_mm512_permutex2var_epi8(lo, v, hi), _mm512_and_si512(v, _mm512_set1_epi8((char)0x80)));
        const uint64_t ws = _mm512_testn_epi8_mask(cls, cls);
        const uint64_t word = _mm512_mask_cmple_epu8_mask(~ws, cls, _mm512_set1_epi8(2));
        uint64_t events = ~(ws | (word & (word << 1)));
        pos += 64u;
        while (events)
        {
            const uint32_t k = (uint32_t)__builtin_ctzll(events);
            events = _blsr_u64(events);
            const uint64_t at = base + k;
            const uint8_t* const p = src + at;
            const uint8_t c = p[0];
            const uint8_t after = p[1];
            if (i == limit)
            {
                pos = at;
                break;
            }
            if ((word >> k) & 1u)
            {
                const uint64_t tail = (~word) >> k;
                if (BUSTER_UNLIKELY(!tail))
                {
                    pos = at;
                    escape = k == 0u;
                    break;
                }
                const unsigned n = (unsigned)__builtin_ctzll(tail);
                const uint8_t next = p[n];
                if (BUSTER_UNLIKELY(next == '\\' || next == '\'' || next == '"' || next >= 128u))
                {
                    pos = at;
                    escape = true;
                    break;
                }
                if ((unsigned)(c - '0') < 10u)
                {
                    uint32_t value = c - '0';
                    bool ok = next != '.';
                    if (n == 2u && c != '0' && (unsigned)(after - '0') < 10u)
                    {
                        value = 10u * value + (after - '0');
                    }
                    else if (n != 1u)
                    {
                        ok = ok && c != '0' && wf_parse_int_3p_fast(p, n, &value);
                    }
                    if (!ok)
                    {
                        pos = at;
                        escape = true;
                        break;
                    }
                    tile->kind[i] = WF_TOK_INT;
                    tile->data[i] = value;
                }
                else
                {
                    names += 1u;
                    if (n <= 8u)
                    {
                        const uint64_t key = wf_load_key8_src(p, n);
                        const uint32_t s = (uint32_t)((key * UINT64_C(0x9e3779b97f4a7c15)) >> (64u - eng->t1s_shift));
                        const WfT1Set8* const st = eng->t1s_sets + s;
                        const __mmask8 hit = _mm256_cmpeq_epi64_mask(_mm256_load_si256((const __m256i*)st->k), _mm256_set1_epi64x((long long)key));
                        if (BUSTER_LIKELY(hit))
                        {
                            const __m256i found = _mm256_maskz_compress_epi64(hit, _mm256_load_si256((const __m256i*)st->dk));
                            const uint64_t dk = (uint64_t)_mm_cvtsi128_si64(_mm256_castsi256_si128(found));
                            tile->data[i] = (uint32_t)dk;
                            tile->kind[i] = (uint8_t)(dk >> 32);
                        }
                        else
                        {
                            tile->tok_len[i] = (uint8_t)n;
                            wf_intern_t1s_miss_ctx(&ctx, i, (uint32_t)at, key, s);
                        }
                        if (BUSTER_UNLIKELY(tagged && !eng->failed))
                        {
                            tile->kind[i] = wf_batch_tag_macro_kind(eng->is_macro_bits, tile->data[i], tile->kind[i]);
                        }
                    }
                    else
                    {
                        bool slow = true;
                        if (n <= 24u && !tagged)
                        {
                            const __m256i key = wf_load_key24_src(p, n);
                            const uint32_t set = (uint32_t)wf_t1_hash24_ymm(key) & eng->t1_mask;
                            slow = wf_t1m_probe1((const uint8_t*)eng->t1_sets, set << 6, _mm512_broadcast_i64x4(key),
                                                gen, valmask, tile->data, tile->kind, i) != 0u;
                        }
                        if (slow)
                        {
                            feed_wide_name(eng, i, (uint32_t)at, n, tagged);
                        }
                    }
                    macros |= tile->kind[i] == WF_TOK_MACRO_IDENT;
                    if (BUSTER_UNLIKELY(eng->failed))
                    {
                        escape = true;
                        break;
                    }
                }
            }
            else
            {
                if (BUSTER_UNLIKELY(c >= 128u))
                {
                    pos = at;
                    escape = true;
                    break;
                }
                const uint8_t ch = c < 64u ? wf_ascii_lut_lo[c] : wf_ascii_lut_hi[c - 64u];
                if (BUSTER_UNLIKELY(ch >= 128u))
                {
                    if (c == '/' && after == '*')
                    {
                        pos = feed_comment(src, at, end);
                        escape = pos == at;
                    }
                    else if (c == '/' && after == '/')
                    {
                        pos = wf_warp_line(eng, at + 2u, end);
                    }
                    else if (c == '"')
                    {
                        bool newline = false;
                        const uint64_t stop = wf_scan_string_src(src, at, end, &newline);
                        if (!newline && stop < end && src[stop] != '\\')
                        {
                            tile->data[i] = (uint32_t)at;
                            tile->kind[i] = WF_TOK_STR;
                            i += 1u;
                            pos = stop;
                        }
                        else
                        {
                            pos = at;
                            escape = true;
                        }
                    }
                    else
                    {
                        pos = at;
                        escape = true;
                    }
                    break;
                }
                if (BUSTER_UNLIKELY((c == '.' && (after == '.' || (unsigned)(after - '0') <= 9u)) ||
                                    (c == '<' && after == '%') || after == '\\'))
                {
                    pos = at;
                    escape = true;
                    break;
                }
                uint8_t kind = ch & (uint8_t)~BUSTER_WF_CLS_DUP;
                if (after < 128u && (wf_op_first[c] & wf_op_second[after]) != 0u)
                {
                    const unsigned idx = (ch + (unsigned)after) & 127u;
                    kind = idx < 64u ? wf_op_merge_lo[idx] : wf_op_merge_hi[idx - 64u];
                    const unsigned n = (c == '<' || c == '>') && c == after && p[2] == '=' ? 3u : 2u;
                    if (n == 3u)
                    {
                        kind = c == '<' ? WF_TOK_SHL_ASSIGN : WF_TOK_SHR_ASSIGN;
                    }
                    if (BUSTER_UNLIKELY(p[n] == '\\'))
                    {
                        pos = at;
                        escape = true;
                        break;
                    }
                    events &= ~_bzhi_u64(UINT64_MAX, k + n);
                    pos = at + n > pos ? at + n : pos;
                }
                tile->kind[i] = kind;
                tile->data[i] = (uint32_t)at;
            }
            i += 1u;
        }
    }
    const uint64_t next = pos < end ? pos : end;
#if BUSTER_FEED_RATE
    f_calls++;
    f_words += names;
    f_events += i - from;
    f_closed += macros ? 0u : (i - from);
    f_bytes += next - eng->lex_pos;
    f_empty += i == from;
#endif
    eng->lex_pos = next;
    eng->stats.total_tokens += i - from;
    eng->stats.total_idents += names;
    eng->stats.l1_hits += names - ctx.total_misses;
    if (i > from)
    {
        eng->lex_stopped_at_dir = false;
        tile->count = i;
        tile->saw_char = false;
        memset(tile->kind + i, 0, BUSTER_WF_TILE_PAD);
        if (next < end)
        {
            bool comma = false;
            eng->lex_in_raw_init = wf_lex_raw_context(eng, tile->kind, i, &comma);
            eng->lex_raw_need_comma = comma;
        }
    }
    *any_macro = macros;
    return i;
}
