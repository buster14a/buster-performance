// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Passive, read-only instrumentation for the #5221 current-main LEX->INTERN store census.
// Disposable study header only; never committed to buster14a/buster.
#ifndef BUSTER_PROBE_5221_H
#define BUSTER_PROBE_5221_H

typedef struct Probe5221 Probe5221;
struct Probe5221
{
    uint64_t lex_core_calls;
    uint64_t lex_iters;
    uint64_t lex_all_word_steps;
    uint64_t lex_prev_len_byte_stores;
    uint64_t lex_skip_emit;
    uint64_t lex_emit;
    uint64_t ntok_hist[65];

    uint64_t cl_kind_1;
    uint64_t cl_kind_2;
    uint64_t cl_len_1;
    uint64_t cl_len_2;
    uint64_t cl_data0_1;
    uint64_t cl_data0_2;
    uint64_t cl_data1_le16_1;
    uint64_t cl_data1_le16_2;
    uint64_t cl_data1_gt16_1;
    uint64_t cl_data1_gt16_2;
    uint64_t cl_data2_1;
    uint64_t cl_data2_2;
    uint64_t cl_data3_1;
    uint64_t cl_data3_2;

    uint64_t scalar_long_word;
    uint64_t scalar_post4_str;
    uint64_t scalar_post5_spell;
    uint64_t scalar_rare_str;
    uint64_t scalar_rare_char;
    uint64_t scalar_rare_pct;
    uint64_t scalar_rare_slash;
    uint64_t scalar_rare_stray;
    uint64_t scalar_raw_bytes_comma;
    uint64_t scalar_raw_bytes;
    uint64_t scalar_pragma_pack;

    uint64_t rewind_split_op;
    uint64_t rewind_exit_prev_len;
    uint64_t rewind_exit_num4;
    uint64_t rewind_exit_piece_join;
    uint64_t rewind_lit_prefix_strip;
    uint64_t rewind_splice_join;
    uint64_t digraph_lt_pct_join;

    uint64_t lex_swaps_from_low;
    uint64_t trans_ll;
    uint64_t trans_lh;
    uint64_t trans_hl;
    uint64_t trans_hh;
    uint64_t call_first_le16;
    uint64_t call_first_gt16;

    uint64_t bp_static_nt_miss;
    uint64_t bp_bimodal2_miss;
    uint64_t bp_lhist4_miss;
    uint64_t bp_lhist8_miss;
    uint64_t bp_lhist12_miss;
    bool bp_inited;
    uint8_t bp_bimodal2;
    uint32_t bp_hist;
    uint8_t bp_pht4[16];
    uint8_t bp_pht8[256];
    uint8_t bp_pht12[4096];

    uint64_t out16_entry_total;
    uint64_t out16_entry_overflow;
    uint64_t out16_entry_src_switch;
    uint64_t out16_entry_same_file_gt64k;
    uint64_t out16_entry_diff_file;
    uint64_t out16_tile_single_base_fail;
    uint64_t span_exact_entry;
    uint64_t span_exact_src_switch;
    uint64_t span_exact_gt64k;
    uint64_t span_exact_rewind;
    uint64_t span_cons_entry;
    uint64_t span_cons_src_switch;
    uint64_t span_cons_gt64k;
    uint64_t span_cons_rewind;
    uint64_t tile_span_entry;
    uint64_t tile_span_src_switch;
    uint64_t tile_span_gt64k;
    uint64_t tile_span_rewind;
    bool tile_span_active;
    uint64_t tile_span_base;
    uint32_t tile_span_src_start;
    bool tile_first_active;
    uint64_t tile_first_base;
    uint32_t tile_first_src_start;

    uint64_t handoff_calls;
    uint64_t handoff_use_raw_calls;
    uint64_t handoff_use_raw_toks;
    uint64_t handoff_tokens_total;
    uint64_t handoff_max_seg_tokens;
    uint64_t handoff_max_tile_count;
    uint64_t handoff_bkt_calls[6];
    uint64_t handoff_bkt_toks[6];

    uint64_t in_tok_total;
    uint64_t in_ident_t1s;
    uint64_t in_ident_t1m;
    uint64_t in_ident_t1l;
    uint64_t in_ident_gt56;
    uint64_t in_int_1;
    uint64_t in_int_2;
    uint64_t in_int_3;
    uint64_t in_int_4p;
    uint64_t in_punct;
    uint64_t in_str;
    uint64_t in_spell;
    uint64_t in_char;
    uint64_t in_int64;
    uint64_t in_raw_bytes;
    uint64_t in_pragma_pack;
    uint64_t in_stray;
    uint64_t in_other;

    uint64_t out_tok_total;
    uint64_t out_ident_kw_mac;
    uint64_t out_int;
    uint64_t out_int64;
    uint64_t out_float;
    uint64_t out_punct;
    uint64_t out_str;
    uint64_t out_spell;
    uint64_t out_pp_number;
    uint64_t out_stray;
    uint64_t out_raw_bytes;
    uint64_t out_pragma_pack;
    uint64_t out_other;

    uint64_t use_decimal_block_calls;
    uint64_t use_decimal_block_ok;
    uint64_t use_decimal_block_punct_toks;
    uint64_t use_fixup_float_calls;
    uint64_t use_fixup_float_hits;
    uint64_t use_compact_skipped_calls;
    uint64_t use_compact_skipped_removed;
    uint64_t use_pp_space_flag_calls;
    uint64_t use_pp_space_flag_punct_hits;
    uint64_t use_pp_space_flag_str_hits;
    uint64_t use_pp_spell_char_src_calls;
    uint64_t use_pp_spell_char_src_punct_reads;
    uint64_t use_pp_resolve_inv_soff_calls;
    uint64_t use_pp_resolve_inv_soff_dyn;
    uint64_t use_pp_resolve_inv_soff_punct;
    uint64_t use_pp_resolve_inv_soff_str;
    uint64_t use_pp_case_e_punct_anchor;
    uint64_t use_pp_case_e_str_anchor;
    uint64_t use_restore_spelled_ints_toks;
};

static Probe5221 p5221;

static inline void p5221_bp_step(uint8_t* ctr, bool taken, uint64_t* misses)
{
    const bool pred = (*ctr >= 2u);
    if (pred != taken)
    {
        *misses += 1u;
    }
    if (taken)
    {
        if (*ctr < 3u)
        {
            *ctr += 1u;
        }
    }
    else if (*ctr > 0u)
    {
        *ctr -= 1u;
    }
}

static void p5221_record_emit(
    const WfEngine* eng, uint64_t pos, uint64_t starts, uint32_t ntok,
    const uint8_t* out_kind, const uint8_t* out_len, const uint32_t* out_data, uint32_t count,
    uint64_t entry_pos, uint32_t entry_src_start,
    uint64_t* span_base, uint32_t* span_src_start, bool* span_active,
    uint64_t* span_base_cons, uint32_t* span_src_start_cons, bool* span_active_cons,
    bool* prev_hi, bool* has_prev)
{
    if (!p5221.bp_inited)
    {
        p5221.bp_inited = true;
        p5221.bp_bimodal2 = 1u;
        for (uint32_t i = 0u; i < 16u; i += 1u)
        {
            p5221.bp_pht4[i] = 1u;
        }
        for (uint32_t i = 0u; i < 256u; i += 1u)
        {
            p5221.bp_pht8[i] = 1u;
        }
        for (uint32_t i = 0u; i < 4096u; i += 1u)
        {
            p5221.bp_pht12[i] = 1u;
        }
    }

    p5221.lex_emit += 1u;
    p5221.ntok_hist[ntok <= 64u ? ntok : 64u] += 1u;

    const bool k_split = (((uintptr_t)(out_kind + count)) & 63u) != 0u;
    const bool l_split = (((uintptr_t)(out_len + count)) & 63u) != 0u;
    const bool d0_split = (((uintptr_t)(out_data + count)) & 63u) != 0u;
    const bool d1_split = (((uintptr_t)(out_data + count + 16u)) & 63u) != 0u;
    p5221.cl_kind_1 += !k_split;
    p5221.cl_kind_2 += k_split;
    p5221.cl_len_1 += !l_split;
    p5221.cl_len_2 += l_split;
    p5221.cl_data0_1 += !d0_split;
    p5221.cl_data0_2 += d0_split;
    if (ntok <= 16u)
    {
        p5221.cl_data1_le16_1 += !d1_split;
        p5221.cl_data1_le16_2 += d1_split;
    }
    else
    {
        p5221.cl_data1_gt16_1 += !d1_split;
        p5221.cl_data1_gt16_2 += d1_split;
        if (ntok > 32u)
        {
            const bool d2_split = (((uintptr_t)(out_data + count + 32u)) & 63u) != 0u;
            p5221.cl_data2_1 += !d2_split;
            p5221.cl_data2_2 += d2_split;
            if (ntok > 48u)
            {
                const bool d3_split = (((uintptr_t)(out_data + count + 48u)) & 63u) != 0u;
                p5221.cl_data3_1 += !d3_split;
                p5221.cl_data3_2 += d3_split;
            }
        }
    }

    const bool hi = ntok > 16u;
    if (*prev_hi != hi)
    {
        p5221.lex_swaps_from_low += 1u;
    }
    if (!(*has_prev))
    {
        *has_prev = true;
        if (hi)
        {
            p5221.call_first_gt16 += 1u;
        }
        else
        {
            p5221.call_first_le16 += 1u;
        }
    }
    else if (!(*prev_hi) && !hi)
    {
        p5221.trans_ll += 1u;
    }
    else if (!(*prev_hi) && hi)
    {
        p5221.trans_lh += 1u;
    }
    else if ((*prev_hi) && !hi)
    {
        p5221.trans_hl += 1u;
    }
    else
    {
        p5221.trans_hh += 1u;
    }
    *prev_hi = hi;

    if (hi)
    {
        p5221.bp_static_nt_miss += 1u;
    }
    p5221_bp_step(&p5221.bp_bimodal2, hi, &p5221.bp_bimodal2_miss);
    p5221_bp_step(&p5221.bp_pht4[p5221.bp_hist & 15u], hi, &p5221.bp_lhist4_miss);
    p5221_bp_step(&p5221.bp_pht8[p5221.bp_hist & 255u], hi, &p5221.bp_lhist8_miss);
    p5221_bp_step(&p5221.bp_pht12[p5221.bp_hist & 4095u], hi, &p5221.bp_lhist12_miss);
    p5221.bp_hist = ((p5221.bp_hist << 1) | (uint32_t)hi) & 4095u;

    if (starts != 0u)
    {
        const uint64_t last_start = pos + 63u - (uint64_t)__builtin_clzll(starts);
        if (last_start < entry_pos)
        {
            p5221.out16_entry_src_switch += 1u;
            p5221.out16_entry_total += 1u;
        }
        else if (last_start - entry_pos > 65535u)
        {
            p5221.out16_entry_overflow += 1u;
            p5221.out16_entry_total += 1u;
        }
        if (eng->cur_src_start != entry_src_start)
        {
            p5221.out16_entry_diff_file += 1u;
        }
        else if (last_start >= entry_pos && last_start - entry_pos > 65535u)
        {
            p5221.out16_entry_same_file_gt64k += 1u;
        }

        if (!p5221.tile_first_active)
        {
            p5221.tile_first_active = true;
            p5221.tile_first_base = pos;
            p5221.tile_first_src_start = eng->cur_src_start;
        }
        else if (eng->cur_src_start != p5221.tile_first_src_start || last_start < p5221.tile_first_base ||
                 last_start - p5221.tile_first_base > 65535u)
        {
            p5221.out16_tile_single_base_fail += 1u;
        }

        if (!p5221.tile_span_active)
        {
            p5221.tile_span_active = true;
            p5221.tile_span_base = pos;
            p5221.tile_span_src_start = eng->cur_src_start;
            p5221.tile_span_entry += 1u;
        }
        else if (eng->cur_src_start != p5221.tile_span_src_start)
        {
            p5221.tile_span_base = pos;
            p5221.tile_span_src_start = eng->cur_src_start;
            p5221.tile_span_src_switch += 1u;
        }
        else if (pos < p5221.tile_span_base)
        {
            p5221.tile_span_base = pos;
            p5221.tile_span_rewind += 1u;
        }
        else if (pos + 63u - p5221.tile_span_base > 65535u)
        {
            p5221.tile_span_base = pos;
            p5221.tile_span_gt64k += 1u;
        }

        if (!(*span_active))
        {
            *span_active = true;
            *span_base = pos;
            *span_src_start = eng->cur_src_start;
            p5221.span_exact_entry += 1u;
        }
        else if (eng->cur_src_start != *span_src_start)
        {
            *span_base = pos;
            *span_src_start = eng->cur_src_start;
            p5221.span_exact_src_switch += 1u;
        }
        else if (pos < *span_base)
        {
            *span_base = pos;
            p5221.span_exact_rewind += 1u;
        }
        else if (last_start - *span_base > 65535u)
        {
            *span_base = pos;
            p5221.span_exact_gt64k += 1u;
        }

        if (!(*span_active_cons))
        {
            *span_active_cons = true;
            *span_base_cons = pos;
            *span_src_start_cons = eng->cur_src_start;
            p5221.span_cons_entry += 1u;
        }
        else if (eng->cur_src_start != *span_src_start_cons)
        {
            *span_base_cons = pos;
            *span_src_start_cons = eng->cur_src_start;
            p5221.span_cons_src_switch += 1u;
        }
        else if (pos < *span_base_cons)
        {
            *span_base_cons = pos;
            p5221.span_cons_rewind += 1u;
        }
        else if (pos + 63u - *span_base_cons > 65535u)
        {
            *span_base_cons = pos;
            p5221.span_cons_gt64k += 1u;
        }
    }
}

static void p5221_record_intern_entry(const WfTile* tile, uint32_t start_count)
{
    const uint32_t count = tile->count;
    if (count > start_count)
    {
        const uint32_t seg = count - start_count;
        p5221.handoff_calls += 1u;
        if (tile->kind == tile->alt_kind)
        {
            p5221.handoff_use_raw_calls += 1u;
            p5221.handoff_use_raw_toks += seg;
        }
        p5221.handoff_tokens_total += seg;
        if (seg > p5221.handoff_max_seg_tokens)
        {
            p5221.handoff_max_seg_tokens = seg;
        }
        if (count > p5221.handoff_max_tile_count)
        {
            p5221.handoff_max_tile_count = count;
        }
        const uint32_t bkt = (seg <= 1024u) ? 0u : (seg <= 4096u) ? 1u : (seg <= 8192u) ? 2u : (seg <= 16384u) ? 3u : (seg <= 49152u) ? 4u : 5u;
        p5221.handoff_bkt_calls[bkt] += 1u;
        p5221.handoff_bkt_toks[bkt] += seg;

        const uint8_t* const kinds = tile->kind;
        const uint8_t* const lens = tile->tok_len;
        p5221.in_tok_total += seg;
        for (uint32_t i = start_count; i < count; i += 1u)
        {
            const uint8_t k = kinds[i];
            const uint8_t l = lens[i];
            if (k == WF_TOK_IDENT)
            {
                if (l <= 8u)
                {
                    p5221.in_ident_t1s += 1u;
                }
                else if (l <= 24u)
                {
                    p5221.in_ident_t1m += 1u;
                }
                else if (l <= 56u)
                {
                    p5221.in_ident_t1l += 1u;
                }
                else
                {
                    p5221.in_ident_gt56 += 1u;
                }
            }
            else if (k == WF_TOK_INT)
            {
                if (l == 1u)
                {
                    p5221.in_int_1 += 1u;
                }
                else if (l == 2u)
                {
                    p5221.in_int_2 += 1u;
                }
                else if (l == 3u)
                {
                    p5221.in_int_3 += 1u;
                }
                else
                {
                    p5221.in_int_4p += 1u;
                }
            }
            else if (k >= WF_TOK_LPAREN && k <= WF_TOK_INC)
            {
                p5221.in_punct += 1u;
            }
            else if (k == WF_TOK_STR)
            {
                p5221.in_str += 1u;
            }
            else if (k == WF_TOK_SPELL)
            {
                p5221.in_spell += 1u;
            }
            else if (k == WF_TOK_CHAR)
            {
                p5221.in_char += 1u;
            }
            else if (k == WF_TOK_INT64)
            {
                p5221.in_int64 += 1u;
            }
            else if (k == WF_TOK_RAW_BYTES)
            {
                p5221.in_raw_bytes += 1u;
            }
            else if (k == WF_TOK_PRAGMA_PACK)
            {
                p5221.in_pragma_pack += 1u;
            }
            else if (k == WF_TOK_STRAY)
            {
                p5221.in_stray += 1u;
            }
            else
            {
                p5221.in_other += 1u;
            }
        }
    }
}

static void p5221_record_intern_exit(const WfTile* tile, uint32_t start_count)
{
    const uint32_t count = tile->count;
    if (count > start_count)
    {
        const uint8_t* const kinds = tile->kind;
        p5221.out_tok_total += (count - start_count);
        for (uint32_t i = start_count; i < count; i += 1u)
        {
            const uint8_t k = kinds[i];
            if (k == WF_TOK_IDENT || k == WF_TOK_MACRO_IDENT || (k >= WF_TOK_KW_FIRST && k <= WF_TOK_KW_LAST))
            {
                p5221.out_ident_kw_mac += 1u;
            }
            else if (k == WF_TOK_INT)
            {
                p5221.out_int += 1u;
            }
            else if (k == WF_TOK_INT64)
            {
                p5221.out_int64 += 1u;
            }
            else if (k == WF_TOK_FLOAT)
            {
                p5221.out_float += 1u;
            }
            else if (k >= WF_TOK_LPAREN && k <= WF_TOK_INC)
            {
                p5221.out_punct += 1u;
            }
            else if (k == WF_TOK_STR)
            {
                p5221.out_str += 1u;
            }
            else if (k == WF_TOK_SPELL)
            {
                p5221.out_spell += 1u;
            }
            else if (k == WF_TOK_PP_NUMBER)
            {
                p5221.out_pp_number += 1u;
            }
            else if (k == WF_TOK_STRAY)
            {
                p5221.out_stray += 1u;
            }
            else if (k == WF_TOK_RAW_BYTES)
            {
                p5221.out_raw_bytes += 1u;
            }
            else if (k == WF_TOK_PRAGMA_PACK)
            {
                p5221.out_pragma_pack += 1u;
            }
            else
            {
                p5221.out_other += 1u;
            }
        }
    }
}

static void p5221_report(FILE* out)
{
    fprintf(out, "P5221_BEGIN\n");
    fprintf(out, "lex_core_calls=%llu lex_iters=%llu lex_all_word_steps=%llu lex_prev_len_byte_stores=%llu lex_skip_emit=%llu lex_emit=%llu\n",
            (unsigned long long)p5221.lex_core_calls, (unsigned long long)p5221.lex_iters,
            (unsigned long long)p5221.lex_all_word_steps, (unsigned long long)p5221.lex_prev_len_byte_stores,
            (unsigned long long)p5221.lex_skip_emit, (unsigned long long)p5221.lex_emit);
    fprintf(out, "cl_kind_1=%llu cl_kind_2=%llu cl_len_1=%llu cl_len_2=%llu cl_data0_1=%llu cl_data0_2=%llu cl_data1_le16_1=%llu cl_data1_le16_2=%llu cl_data1_gt16_1=%llu cl_data1_gt16_2=%llu cl_data2_1=%llu cl_data2_2=%llu cl_data3_1=%llu cl_data3_2=%llu\n",
            (unsigned long long)p5221.cl_kind_1, (unsigned long long)p5221.cl_kind_2,
            (unsigned long long)p5221.cl_len_1, (unsigned long long)p5221.cl_len_2,
            (unsigned long long)p5221.cl_data0_1, (unsigned long long)p5221.cl_data0_2,
            (unsigned long long)p5221.cl_data1_le16_1, (unsigned long long)p5221.cl_data1_le16_2,
            (unsigned long long)p5221.cl_data1_gt16_1, (unsigned long long)p5221.cl_data1_gt16_2,
            (unsigned long long)p5221.cl_data2_1, (unsigned long long)p5221.cl_data2_2,
            (unsigned long long)p5221.cl_data3_1, (unsigned long long)p5221.cl_data3_2);
    fprintf(out, "scalar_long_word=%llu scalar_post4_str=%llu scalar_post5_spell=%llu scalar_rare_str=%llu scalar_rare_char=%llu scalar_rare_pct=%llu scalar_rare_slash=%llu scalar_rare_stray=%llu scalar_raw_bytes_comma=%llu scalar_raw_bytes=%llu scalar_pragma_pack=%llu\n",
            (unsigned long long)p5221.scalar_long_word, (unsigned long long)p5221.scalar_post4_str,
            (unsigned long long)p5221.scalar_post5_spell, (unsigned long long)p5221.scalar_rare_str,
            (unsigned long long)p5221.scalar_rare_char, (unsigned long long)p5221.scalar_rare_pct,
            (unsigned long long)p5221.scalar_rare_slash, (unsigned long long)p5221.scalar_rare_stray,
            (unsigned long long)p5221.scalar_raw_bytes_comma, (unsigned long long)p5221.scalar_raw_bytes,
            (unsigned long long)p5221.scalar_pragma_pack);
    fprintf(out, "rewind_split_op=%llu rewind_exit_prev_len=%llu rewind_exit_num4=%llu rewind_exit_piece_join=%llu rewind_lit_prefix_strip=%llu rewind_splice_join=%llu digraph_lt_pct_join=%llu\n",
            (unsigned long long)p5221.rewind_split_op, (unsigned long long)p5221.rewind_exit_prev_len,
            (unsigned long long)p5221.rewind_exit_num4, (unsigned long long)p5221.rewind_exit_piece_join,
            (unsigned long long)p5221.rewind_lit_prefix_strip, (unsigned long long)p5221.rewind_splice_join,
            (unsigned long long)p5221.digraph_lt_pct_join);
    fprintf(out, "lex_swaps_from_low=%llu trans_ll=%llu trans_lh=%llu trans_hl=%llu trans_hh=%llu call_first_le16=%llu call_first_gt16=%llu\n",
            (unsigned long long)p5221.lex_swaps_from_low, (unsigned long long)p5221.trans_ll,
            (unsigned long long)p5221.trans_lh, (unsigned long long)p5221.trans_hl,
            (unsigned long long)p5221.trans_hh, (unsigned long long)p5221.call_first_le16,
            (unsigned long long)p5221.call_first_gt16);
    fprintf(out, "bp_static_nt_miss=%llu bp_bimodal2_miss=%llu bp_lhist4_miss=%llu bp_lhist8_miss=%llu bp_lhist12_miss=%llu\n",
            (unsigned long long)p5221.bp_static_nt_miss, (unsigned long long)p5221.bp_bimodal2_miss,
            (unsigned long long)p5221.bp_lhist4_miss, (unsigned long long)p5221.bp_lhist8_miss,
            (unsigned long long)p5221.bp_lhist12_miss);
    fprintf(out, "out16_entry_total=%llu out16_entry_overflow=%llu out16_entry_src_switch=%llu out16_entry_same_file_gt64k=%llu out16_entry_diff_file=%llu out16_tile_single_base_fail=%llu span_exact_entry=%llu span_exact_src_switch=%llu span_exact_gt64k=%llu span_exact_rewind=%llu span_cons_entry=%llu span_cons_src_switch=%llu span_cons_gt64k=%llu span_cons_rewind=%llu tile_span_entry=%llu tile_span_src_switch=%llu tile_span_gt64k=%llu tile_span_rewind=%llu\n",
            (unsigned long long)p5221.out16_entry_total, (unsigned long long)p5221.out16_entry_overflow,
            (unsigned long long)p5221.out16_entry_src_switch, (unsigned long long)p5221.out16_entry_same_file_gt64k,
            (unsigned long long)p5221.out16_entry_diff_file, (unsigned long long)p5221.out16_tile_single_base_fail,
            (unsigned long long)p5221.span_exact_entry, (unsigned long long)p5221.span_exact_src_switch,
            (unsigned long long)p5221.span_exact_gt64k, (unsigned long long)p5221.span_exact_rewind,
            (unsigned long long)p5221.span_cons_entry, (unsigned long long)p5221.span_cons_src_switch,
            (unsigned long long)p5221.span_cons_gt64k, (unsigned long long)p5221.span_cons_rewind,
            (unsigned long long)p5221.tile_span_entry, (unsigned long long)p5221.tile_span_src_switch,
            (unsigned long long)p5221.tile_span_gt64k, (unsigned long long)p5221.tile_span_rewind);
    fprintf(out, "handoff_calls=%llu handoff_use_raw_calls=%llu handoff_use_raw_toks=%llu handoff_tokens_total=%llu handoff_max_seg_tokens=%llu handoff_max_tile_count=%llu\n",
            (unsigned long long)p5221.handoff_calls, (unsigned long long)p5221.handoff_use_raw_calls,
            (unsigned long long)p5221.handoff_use_raw_toks, (unsigned long long)p5221.handoff_tokens_total,
            (unsigned long long)p5221.handoff_max_seg_tokens, (unsigned long long)p5221.handoff_max_tile_count);
    fprintf(out, "handoff_bkt_calls=%llu,%llu,%llu,%llu,%llu,%llu handoff_bkt_toks=%llu,%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)p5221.handoff_bkt_calls[0], (unsigned long long)p5221.handoff_bkt_calls[1],
            (unsigned long long)p5221.handoff_bkt_calls[2], (unsigned long long)p5221.handoff_bkt_calls[3],
            (unsigned long long)p5221.handoff_bkt_calls[4], (unsigned long long)p5221.handoff_bkt_calls[5],
            (unsigned long long)p5221.handoff_bkt_toks[0], (unsigned long long)p5221.handoff_bkt_toks[1],
            (unsigned long long)p5221.handoff_bkt_toks[2], (unsigned long long)p5221.handoff_bkt_toks[3],
            (unsigned long long)p5221.handoff_bkt_toks[4], (unsigned long long)p5221.handoff_bkt_toks[5]);
    fprintf(out, "in_tok_total=%llu in_ident_t1s=%llu in_ident_t1m=%llu in_ident_t1l=%llu in_ident_gt56=%llu in_int_1=%llu in_int_2=%llu in_int_3=%llu in_int_4p=%llu in_punct=%llu in_str=%llu in_spell=%llu in_char=%llu in_int64=%llu in_raw_bytes=%llu in_pragma_pack=%llu in_stray=%llu in_other=%llu\n",
            (unsigned long long)p5221.in_tok_total, (unsigned long long)p5221.in_ident_t1s,
            (unsigned long long)p5221.in_ident_t1m, (unsigned long long)p5221.in_ident_t1l,
            (unsigned long long)p5221.in_ident_gt56, (unsigned long long)p5221.in_int_1,
            (unsigned long long)p5221.in_int_2, (unsigned long long)p5221.in_int_3,
            (unsigned long long)p5221.in_int_4p, (unsigned long long)p5221.in_punct,
            (unsigned long long)p5221.in_str, (unsigned long long)p5221.in_spell,
            (unsigned long long)p5221.in_char, (unsigned long long)p5221.in_int64,
            (unsigned long long)p5221.in_raw_bytes, (unsigned long long)p5221.in_pragma_pack,
            (unsigned long long)p5221.in_stray, (unsigned long long)p5221.in_other);
    fprintf(out, "out_tok_total=%llu out_ident_kw_mac=%llu out_int=%llu out_int64=%llu out_float=%llu out_punct=%llu out_str=%llu out_spell=%llu out_pp_number=%llu out_stray=%llu out_raw_bytes=%llu out_pragma_pack=%llu out_other=%llu\n",
            (unsigned long long)p5221.out_tok_total, (unsigned long long)p5221.out_ident_kw_mac,
            (unsigned long long)p5221.out_int, (unsigned long long)p5221.out_int64,
            (unsigned long long)p5221.out_float, (unsigned long long)p5221.out_punct,
            (unsigned long long)p5221.out_str, (unsigned long long)p5221.out_spell,
            (unsigned long long)p5221.out_pp_number, (unsigned long long)p5221.out_stray,
            (unsigned long long)p5221.out_raw_bytes, (unsigned long long)p5221.out_pragma_pack,
            (unsigned long long)p5221.out_other);
    fprintf(out, "use_decimal_block_calls=%llu use_decimal_block_ok=%llu use_decimal_block_punct_toks=%llu use_fixup_float_calls=%llu use_fixup_float_hits=%llu use_compact_skipped_calls=%llu use_compact_skipped_removed=%llu use_pp_space_flag_calls=%llu use_pp_space_flag_punct_hits=%llu use_pp_space_flag_str_hits=%llu use_pp_spell_char_src_calls=%llu use_pp_spell_char_src_punct_reads=%llu use_pp_resolve_inv_soff_calls=%llu use_pp_resolve_inv_soff_dyn=%llu use_pp_resolve_inv_soff_punct=%llu use_pp_resolve_inv_soff_str=%llu use_pp_case_e_punct_anchor=%llu use_pp_case_e_str_anchor=%llu use_restore_spelled_ints_toks=%llu\n",
            (unsigned long long)p5221.use_decimal_block_calls, (unsigned long long)p5221.use_decimal_block_ok,
            (unsigned long long)p5221.use_decimal_block_punct_toks,
            (unsigned long long)p5221.use_fixup_float_calls, (unsigned long long)p5221.use_fixup_float_hits,
            (unsigned long long)p5221.use_compact_skipped_calls, (unsigned long long)p5221.use_compact_skipped_removed,
            (unsigned long long)p5221.use_pp_space_flag_calls, (unsigned long long)p5221.use_pp_space_flag_punct_hits,
            (unsigned long long)p5221.use_pp_space_flag_str_hits,
            (unsigned long long)p5221.use_pp_spell_char_src_calls, (unsigned long long)p5221.use_pp_spell_char_src_punct_reads,
            (unsigned long long)p5221.use_pp_resolve_inv_soff_calls, (unsigned long long)p5221.use_pp_resolve_inv_soff_dyn,
            (unsigned long long)p5221.use_pp_resolve_inv_soff_punct, (unsigned long long)p5221.use_pp_resolve_inv_soff_str,
            (unsigned long long)p5221.use_pp_case_e_punct_anchor, (unsigned long long)p5221.use_pp_case_e_str_anchor,
            (unsigned long long)p5221.use_restore_spelled_ints_toks);
    fprintf(out, "ntok_hist=");
    for (uint32_t k = 0u; k <= 64u; k += 1u)
    {
        fprintf(out, "%s%llu", k == 0u ? "" : ",", (unsigned long long)p5221.ntok_hist[k]);
    }
    fprintf(out, "\nP5221_END\n");
}

#endif
