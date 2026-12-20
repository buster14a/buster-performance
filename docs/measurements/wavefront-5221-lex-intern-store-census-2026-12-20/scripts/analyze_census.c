// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Parses raw_counts.txt from the #5221 passive census, asserts 0-token conservation residuals,
// computes exact store widths, cache-line crossings, Markov entropies, Experiment 1 & 2 ceilings,
// and writes summary TSV tables into the output directory.
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Record Record;
struct Record
{
    char name[64];
    uint64_t lex_core_calls;
    uint64_t lex_iters;
    uint64_t lex_all_word_steps;
    uint64_t lex_prev_len_byte_stores;
    uint64_t lex_skip_emit;
    uint64_t lex_emit;
    uint64_t ntok_hist[65];

    uint64_t cl_kind_1, cl_kind_2;
    uint64_t cl_len_1, cl_len_2;
    uint64_t cl_data0_1, cl_data0_2;
    uint64_t cl_data1_le16_1, cl_data1_le16_2;
    uint64_t cl_data1_gt16_1, cl_data1_gt16_2;
    uint64_t cl_data2_1, cl_data2_2;
    uint64_t cl_data3_1, cl_data3_2;

    uint64_t scalar_long_word, scalar_post4_str, scalar_post5_spell;
    uint64_t scalar_rare_str, scalar_rare_char, scalar_rare_pct, scalar_rare_slash, scalar_rare_stray;
    uint64_t scalar_raw_bytes_comma, scalar_raw_bytes, scalar_pragma_pack;

    uint64_t rewind_split_op, rewind_exit_prev_len, rewind_exit_num4, rewind_exit_piece_join;
    uint64_t rewind_lit_prefix_strip, rewind_splice_join, digraph_lt_pct_join;

    uint64_t lex_swaps_from_low, trans_ll, trans_lh, trans_hl, trans_hh;
    uint64_t call_first_le16, call_first_gt16;

    uint64_t bp_static_nt_miss, bp_bimodal2_miss, bp_lhist4_miss, bp_lhist8_miss, bp_lhist12_miss;

    uint64_t out16_entry_total, out16_entry_overflow, out16_entry_src_switch;
    uint64_t out16_entry_same_file_gt64k, out16_entry_diff_file, out16_tile_single_base_fail;
    uint64_t span_exact_entry, span_exact_src_switch, span_exact_gt64k, span_exact_rewind;
    uint64_t span_cons_entry, span_cons_src_switch, span_cons_gt64k, span_cons_rewind;
    uint64_t tile_span_entry, tile_span_src_switch, tile_span_gt64k, tile_span_rewind;

    uint64_t handoff_calls, handoff_use_raw_calls, handoff_use_raw_toks;
    uint64_t handoff_tokens_total, handoff_max_seg_tokens, handoff_max_tile_count;
    uint64_t handoff_bkt_calls[6];
    uint64_t handoff_bkt_toks[6];

    uint64_t in_tok_total;
    uint64_t in_ident_t1s, in_ident_t1m, in_ident_t1l, in_ident_gt56;
    uint64_t in_int_1, in_int_2, in_int_3, in_int_4p;
    uint64_t in_punct, in_str, in_spell, in_char, in_int64, in_raw_bytes, in_pragma_pack, in_stray, in_other;

    uint64_t out_tok_total;
    uint64_t out_ident_kw_mac, out_int, out_int64, out_float;
    uint64_t out_punct, out_str, out_spell, out_pp_number, out_stray, out_raw_bytes, out_pragma_pack, out_other;

    uint64_t use_decimal_block_calls, use_decimal_block_ok, use_decimal_block_punct_toks;
    uint64_t use_fixup_float_calls, use_fixup_float_hits;
    uint64_t use_compact_skipped_calls, use_compact_skipped_removed;
    uint64_t use_pp_space_flag_calls, use_pp_space_flag_punct_hits, use_pp_space_flag_str_hits;
    uint64_t use_pp_spell_char_src_calls, use_pp_spell_char_src_punct_reads;
    uint64_t use_pp_resolve_inv_soff_calls, use_pp_resolve_inv_soff_dyn;
    uint64_t use_pp_resolve_inv_soff_punct, use_pp_resolve_inv_soff_str;
    uint64_t use_pp_case_e_punct_anchor, use_pp_case_e_str_anchor;
    uint64_t use_restore_spelled_ints_toks;
};

static double bin_entropy(double p)
{
    double h = 0.0;
    if (p > 0.0 && p < 1.0)
    {
        h = -(p * log2(p) + (1.0 - p) * log2(1.0 - p));
    }
    return h;
}

static uint32_t hist_quantile(const uint64_t hist[65], uint64_t total, double q)
{
    uint32_t res = 0u;
    if (total != 0u)
    {
        const uint64_t target = (uint64_t)ceil((double)total * q);
        uint64_t acc = 0u;
        for (uint32_t k = 0u; k <= 64u; k += 1u)
        {
            acc += hist[k];
            if (acc >= target)
            {
                res = k;
                break;
            }
        }
    }
    return res;
}

static void parse_csv_u64(const char* s, uint64_t* out, uint32_t n)
{
    const char* p = s;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        char* end = NULL;
        out[i] = strtoull(p, &end, 10);
        if (end == NULL || *end != ',')
        {
            break;
        }
        p = end + 1;
    }
}

static void assign_field(Record* r, const char* key, const char* val)
{
#define F(nm) else if (strcmp(key, #nm) == 0) { r->nm = strtoull(val, NULL, 10); }
    if (strcmp(key, "ntok_hist") == 0)
    {
        parse_csv_u64(val, r->ntok_hist, 65u);
    }
    else if (strcmp(key, "handoff_bkt_calls") == 0)
    {
        parse_csv_u64(val, r->handoff_bkt_calls, 6u);
    }
    else if (strcmp(key, "handoff_bkt_toks") == 0)
    {
        parse_csv_u64(val, r->handoff_bkt_toks, 6u);
    }
    F(lex_core_calls) F(lex_iters) F(lex_all_word_steps) F(lex_prev_len_byte_stores) F(lex_skip_emit) F(lex_emit)
    F(cl_kind_1) F(cl_kind_2) F(cl_len_1) F(cl_len_2) F(cl_data0_1) F(cl_data0_2)
    F(cl_data1_le16_1) F(cl_data1_le16_2) F(cl_data1_gt16_1) F(cl_data1_gt16_2)
    F(cl_data2_1) F(cl_data2_2) F(cl_data3_1) F(cl_data3_2)
    F(scalar_long_word) F(scalar_post4_str) F(scalar_post5_spell)
    F(scalar_rare_str) F(scalar_rare_char) F(scalar_rare_pct) F(scalar_rare_slash) F(scalar_rare_stray)
    F(scalar_raw_bytes_comma) F(scalar_raw_bytes) F(scalar_pragma_pack)
    F(rewind_split_op) F(rewind_exit_prev_len) F(rewind_exit_num4) F(rewind_exit_piece_join)
    F(rewind_lit_prefix_strip) F(rewind_splice_join) F(digraph_lt_pct_join)
    F(lex_swaps_from_low) F(trans_ll) F(trans_lh) F(trans_hl) F(trans_hh)
    F(call_first_le16) F(call_first_gt16)
    F(bp_static_nt_miss) F(bp_bimodal2_miss) F(bp_lhist4_miss) F(bp_lhist8_miss) F(bp_lhist12_miss)
    F(out16_entry_total) F(out16_entry_overflow) F(out16_entry_src_switch)
    F(out16_entry_same_file_gt64k) F(out16_entry_diff_file) F(out16_tile_single_base_fail)
    F(span_exact_entry) F(span_exact_src_switch) F(span_exact_gt64k) F(span_exact_rewind)
    F(span_cons_entry) F(span_cons_src_switch) F(span_cons_gt64k) F(span_cons_rewind)
    F(tile_span_entry) F(tile_span_src_switch) F(tile_span_gt64k) F(tile_span_rewind)
    F(handoff_calls) F(handoff_use_raw_calls) F(handoff_use_raw_toks)
    F(handoff_tokens_total) F(handoff_max_seg_tokens) F(handoff_max_tile_count)
    F(in_tok_total) F(in_ident_t1s) F(in_ident_t1m) F(in_ident_t1l) F(in_ident_gt56)
    F(in_int_1) F(in_int_2) F(in_int_3) F(in_int_4p)
    F(in_punct) F(in_str) F(in_spell) F(in_char) F(in_int64) F(in_raw_bytes) F(in_pragma_pack) F(in_stray) F(in_other)
    F(out_tok_total) F(out_ident_kw_mac) F(out_int) F(out_int64) F(out_float)
    F(out_punct) F(out_str) F(out_spell) F(out_pp_number) F(out_stray) F(out_raw_bytes) F(out_pragma_pack) F(out_other)
    F(use_decimal_block_calls) F(use_decimal_block_ok) F(use_decimal_block_punct_toks)
    F(use_fixup_float_calls) F(use_fixup_float_hits)
    F(use_compact_skipped_calls) F(use_compact_skipped_removed)
    F(use_pp_space_flag_calls) F(use_pp_space_flag_punct_hits) F(use_pp_space_flag_str_hits)
    F(use_pp_spell_char_src_calls) F(use_pp_spell_char_src_punct_reads)
    F(use_pp_resolve_inv_soff_calls) F(use_pp_resolve_inv_soff_dyn)
    F(use_pp_resolve_inv_soff_punct) F(use_pp_resolve_inv_soff_str)
    F(use_pp_case_e_punct_anchor) F(use_pp_case_e_str_anchor)
    F(use_restore_spelled_ints_toks)
#undef F
}

int main(int argc, char** argv)
{
    int rc = 0;
    if (argc != 3)
    {
        fprintf(stderr, "usage: %s raw_counts.txt out_dir\n", argv[0]);
        rc = 2;
    }
    else
    {
        FILE* const fin = fopen(argv[1], "rb");
        if (fin == NULL)
        {
            perror("fopen raw_counts");
            rc = 1;
        }
        else
        {
            Record recs[32];
            uint32_t nrec = 0u;
            memset(recs, 0, sizeof(recs));
            char line[8192];
            Record* cur = NULL;
            while (fgets(line, (int)sizeof(line), fin) != NULL)
            {
                if (strncmp(line, "=== ", 4u) == 0)
                {
                    if (nrec < 32u)
                    {
                        cur = &recs[nrec++];
                        char* p = line + 4;
                        char* e = strstr(p, " ===");
                        if (e != NULL)
                        {
                            *e = '\0';
                        }
                        snprintf(cur->name, sizeof(cur->name), "%s", p);
                    }
                }
                else if (cur != NULL && strncmp(line, "P5221_", 6u) != 0)
                {
                    char* tok = strtok(line, " \t\r\n");
                    while (tok != NULL)
                    {
                        char* eq = strchr(tok, '=');
                        if (eq != NULL)
                        {
                            *eq = '\0';
                            assign_field(cur, tok, eq + 1);
                        }
                        tok = strtok(NULL, " \t\r\n");
                    }
                }
            }
            fclose(fin);

            char p1[1024], p2[1024], p3[1024], p4[1024], p5[1024];
            snprintf(p1, sizeof(p1), "%s/summary_emissions_stores.tsv", argv[2]);
            snprintf(p2, sizeof(p2), "%s/summary_exp1_branch.tsv", argv[2]);
            snprintf(p3, sizeof(p3), "%s/summary_exp2_spans_traffic.tsv", argv[2]);
            snprintf(p4, sizeof(p4), "%s/summary_residency.tsv", argv[2]);
            snprintf(p5, sizeof(p5), "%s/summary_ntok_hist.tsv", argv[2]);

            FILE* f1 = fopen(p1, "wb");
            FILE* f2 = fopen(p2, "wb");
            FILE* f3 = fopen(p3, "wb");
            FILE* f4 = fopen(p4, "wb");
            FILE* f5 = fopen(p5, "wb");
            if (f1 == NULL || f2 == NULL || f3 == NULL || f4 == NULL || f5 == NULL)
            {
                fprintf(stderr, "failed to open output TSVs\n");
                rc = 1;
            }
            else
            {
                fprintf(f1, "workload\tlex_emit\tntok_0\tntok_1_16\tntok_le16\tle16_pct\tntok_17_32\tntok_33_48\tntok_49_64\tmean_ntok\tp50\tp90\tp99\tvec_toks\tscalar_toks\trewound_toks\tin_tok_total\tresid_toks\tvec_store_insns\tstore_MB\tlive_6B_MB\tstore_vs_live_x\tkind_overwrite_x\tl1d_lines_total\tl1d_lines_per_emit\texp1_skipped_stores\texp1_skipped_l1d_lines\texp1_l1d_line_cut_pct\n");
                fprintf(f2, "workload\tlex_emit\tgt16\tgt16_pct\tswaps_from_low\ttrans_ll\ttrans_lh\ttrans_hl\ttrans_hh\tp_h_given_l_pct\tp_h_given_h_pct\th_marg_bits\th_cond_bits\tbp_static_nt_miss\tbp_bimodal2_miss\tbp_lhist4_miss\tbp_lhist8_miss\tbp_lhist12_miss\tbp_lhist12_rate_pct\texp1_opt_save_1c_Mcyc\texp1_opt_save_2ins_Mcyc\tbreakeven_bmiss_25p6_pct\tbreakeven_bmiss_35_pct\tmodel_bmiss_pen_25p6_Mcyc\tmodel_net_Mcyc\n");
                fprintf(f3, "workload\tin_tok_total\tout_tok_total\tout16_entry_total\tout16_entry_diff_file\tout16_entry_same_file_gt64k\tout16_entry_underflow\tout16_tile_single_base_fail\ttile_spans_total\ttile_span_gt64k\ttile_span_src_switch\ttile_span_meta_KiB\trewind_split_op\tident_in\tint_in\toverwritten_intern\tkept_off_out\tkept_off_pct\tpunct_out\tstr_out\tspell_out\tstock_live_data_wr_MB\texp2a_live_wr_MB\texp2a_wr_delta_kB\texp2a_wr_delta_pct\tstock_intern_rd_MB\texp2a_intern_rd_MB\texp2b_live_wr_MB\tuse_dec_blk_calls\tuse_dec_blk_puncts\tuse_float_hits\tuse_pp_space_punct\tuse_pp_spell_char_punct\tuse_pp_line_anchor_punct\tuse_restore_spell\n");
                fprintf(f4, "workload\thandoff_calls\tuse_raw_pct\thandoff_tokens\tmax_seg_toks\tmax_seg_KiB\tmax_tile_count\tl1d_le6KiB_tok_pct\tl1d_le24KiB_tok_pct\tl1d_le48KiB_tok_pct\tl2_48_96KiB_tok_pct\tl2_96_288KiB_tok_pct\tgt288KiB_tok_pct\tgt288KiB_calls\n");
                fprintf(f5, "workload");
                for (uint32_t k = 0u; k <= 64u; k += 1u)
                {
                    fprintf(f5, "\tn%u", k);
                }
                fprintf(f5, "\n");

                for (uint32_t i = 0u; i < nrec; i += 1u)
                {
                    const Record* const r = &recs[i];
                    uint64_t vec_toks = 0u, n0 = r->ntok_hist[0], n1_16 = 0u, n17_32 = 0u, n33_48 = 0u, n49_64 = 0u;
                    for (uint32_t k = 1u; k <= 64u; k += 1u)
                    {
                        vec_toks += (uint64_t)k * r->ntok_hist[k];
                        if (k <= 16u) n1_16 += r->ntok_hist[k];
                        else if (k <= 32u) n17_32 += r->ntok_hist[k];
                        else if (k <= 48u) n33_48 += r->ntok_hist[k];
                        else n49_64 += r->ntok_hist[k];
                    }
                    const uint64_t nle16 = n0 + n1_16;
                    const uint64_t ngt16 = n17_32 + n33_48 + n49_64;
                    const uint64_t ngt32 = n33_48 + n49_64;
                    const uint64_t ngt48 = n49_64;
                    const uint64_t scalar_toks = r->scalar_long_word + r->scalar_post4_str + r->scalar_post5_spell +
                                                 r->scalar_rare_str + r->scalar_rare_char + r->scalar_rare_pct +
                                                 r->scalar_rare_slash + r->scalar_rare_stray +
                                                 r->scalar_raw_bytes_comma + r->scalar_raw_bytes + r->scalar_pragma_pack;
                    const uint64_t rewound_toks = r->rewind_split_op + r->rewind_exit_prev_len + r->rewind_exit_num4 +
                                                  r->rewind_exit_piece_join + r->rewind_lit_prefix_strip + r->rewind_splice_join;
                    const int64_t resid = (int64_t)(vec_toks + scalar_toks - rewound_toks) - (int64_t)r->in_tok_total;
                    const int64_t out_resid = (int64_t)(r->in_tok_total - r->use_compact_skipped_removed) - (int64_t)r->out_tok_total;
                    if (resid != 0 || out_resid != 0 || (nle16 + ngt16) != r->lex_emit)
                    {
                        fprintf(stderr, "CONSERVATION FAIL on %s: resid=%lld out_resid=%lld emit_chk=%llu vs %llu\n",
                                r->name, (long long)resid, (long long)out_resid,
                                (unsigned long long)(nle16 + ngt16), (unsigned long long)r->lex_emit);
                        rc = 1;
                    }

                    const uint64_t vec_store_insns = 4u * r->lex_emit + ngt32 + ngt48;
                    const uint64_t store_bytes = 64u * vec_store_insns;
                    const uint64_t live_6b = 6u * r->in_tok_total;
                    const double mean_ntok = (double)vec_toks / (double)r->lex_emit;
                    const double kind_overwrite = (64.0 * (double)r->lex_emit) / (double)vec_toks;
                    const uint64_t l1d_lines =
                        r->cl_kind_1 + 2u * r->cl_kind_2 +
                        r->cl_len_1 + 2u * r->cl_len_2 +
                        r->cl_data0_1 + 2u * r->cl_data0_2 +
                        r->cl_data1_le16_1 + 2u * r->cl_data1_le16_2 +
                        r->cl_data1_gt16_1 + 2u * r->cl_data1_gt16_2 +
                        r->cl_data2_1 + 2u * r->cl_data2_2 +
                        r->cl_data3_1 + 2u * r->cl_data3_2;
                    const uint64_t exp1_skip_lines = r->cl_data1_le16_1 + 2u * r->cl_data1_le16_2;

                    fprintf(f1, "%s\t%llu\t%llu\t%llu\t%llu\t%.2f\t%llu\t%llu\t%llu\t%.2f\t%u\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%lld\t%llu\t%.3f\t%.3f\t%.2f\t%.2f\t%llu\t%.2f\t%llu\t%llu\t%.2f\n",
                            r->name, (unsigned long long)r->lex_emit, (unsigned long long)n0,
                            (unsigned long long)n1_16, (unsigned long long)nle16, 100.0 * (double)nle16 / (double)r->lex_emit,
                            (unsigned long long)n17_32, (unsigned long long)n33_48, (unsigned long long)n49_64,
                            mean_ntok, hist_quantile(r->ntok_hist, r->lex_emit, 0.50),
                            hist_quantile(r->ntok_hist, r->lex_emit, 0.90), hist_quantile(r->ntok_hist, r->lex_emit, 0.99),
                            (unsigned long long)vec_toks, (unsigned long long)scalar_toks, (unsigned long long)rewound_toks,
                            (unsigned long long)r->in_tok_total, (long long)resid, (unsigned long long)vec_store_insns,
                            (double)store_bytes / 1e6, (double)live_6b / 1e6, (double)store_bytes / (double)live_6b,
                            kind_overwrite, (unsigned long long)l1d_lines, (double)l1d_lines / (double)r->lex_emit,
                            (unsigned long long)nle16, (unsigned long long)exp1_skip_lines,
                            100.0 * (double)exp1_skip_lines / (double)l1d_lines);

                    const double p_h = (double)ngt16 / (double)r->lex_emit;
                    const uint64_t from_l = r->trans_ll + r->trans_lh;
                    const uint64_t from_h = r->trans_hl + r->trans_hh;
                    const uint64_t t_tot = from_l + from_h;
                    const double p_hl = from_l != 0u ? (double)r->trans_lh / (double)from_l : 0.0;
                    const double p_hh = from_h != 0u ? (double)r->trans_hh / (double)from_h : 0.0;
                    const double h_marg = bin_entropy(p_h);
                    const double h_cond = t_tot != 0u
                        ? ((double)from_l / (double)t_tot) * bin_entropy(p_hl) +
                          ((double)from_h / (double)t_tot) * bin_entropy(p_hh)
                        : 0.0;
                    // Optimistic upper bound 1: 1.0 cyc per skipped store; upper bound 2: 2 net insns / 3.5 IPC (0.571 cyc/skip) minus 3 insns / 3.5 IPC on taken (>16)
                    const double save_1c_m = (double)nle16 / 1e6;
                    const double save_2ins_m = ((2.0 * (double)nle16 - 3.0 * (double)ngt16) / 3.5) / 1e6;
                    const double be_25p6 = (100.0 * (save_1c_m * 1e6 / 25.6)) / (double)r->lex_emit;
                    const double be_35 = (100.0 * (save_1c_m * 1e6 / 35.0)) / (double)r->lex_emit;
                    const double pen_25p6_m = ((double)r->bp_lhist12_miss * 25.6) / 1e6;
                    const double net_m = save_1c_m - pen_25p6_m;

                    fprintf(f2, "%s\t%llu\t%llu\t%.2f\t%llu\t%llu\t%llu\t%llu\t%llu\t%.2f\t%.2f\t%.3f\t%.3f\t%llu\t%llu\t%llu\t%llu\t%llu\t%.2f\t%.4f\t%.4f\t%.2f\t%.2f\t%.4f\t%+.4f\n",
                            r->name, (unsigned long long)r->lex_emit, (unsigned long long)ngt16, 100.0 * p_h,
                            (unsigned long long)r->lex_swaps_from_low,
                            (unsigned long long)r->trans_ll, (unsigned long long)r->trans_lh,
                            (unsigned long long)r->trans_hl, (unsigned long long)r->trans_hh,
                            100.0 * p_hl, 100.0 * p_hh, h_marg, h_cond,
                            (unsigned long long)r->bp_static_nt_miss, (unsigned long long)r->bp_bimodal2_miss,
                            (unsigned long long)r->bp_lhist4_miss, (unsigned long long)r->bp_lhist8_miss,
                            (unsigned long long)r->bp_lhist12_miss, 100.0 * (double)r->bp_lhist12_miss / (double)r->lex_emit,
                            save_1c_m, save_2ins_m, be_25p6, be_35, pen_25p6_m, net_m);

                    const uint64_t tile_spans = r->tile_span_entry + r->tile_span_src_switch + r->tile_span_gt64k + r->tile_span_rewind;
                    const uint64_t ident_in = r->in_ident_t1s + r->in_ident_t1m + r->in_ident_t1l + r->in_ident_gt56;
                    const uint64_t int_in = r->in_int_1 + r->in_int_2 + r->in_int_3 + r->in_int_4p;
                    const uint64_t overwritten = r->out_ident_kw_mac + r->out_int + r->out_int64 + r->out_float;
                    const uint64_t kept_off = r->out_punct + r->out_str + r->out_spell + r->out_pp_number + r->out_stray;
                    const uint64_t non_off_out = r->out_raw_bytes + r->out_pragma_pack;
                    const uint64_t stock_wr_B = 4u * r->in_tok_total + 4u * overwritten;
                    // Experiment 2A: 2B rel16 for all offset tokens + 4B direct for non-offset LEX payloads + 8B/span + 4B tile->data write in INTERN for all (overwritten + kept_off)
                    const uint64_t exp2a_wr_B = 2u * (r->in_tok_total - non_off_out) + 4u * non_off_out +
                                                8u * tile_spans + 4u * (overwritten + kept_off);
                    // Experiment 2B: 1B sp_v rel8 for all offset tokens + 4B direct for non-offset + 8B/emit_block + 4B tile->data write in INTERN
                    const uint64_t exp2b_wr_B = 1u * (r->in_tok_total - non_off_out) + 4u * non_off_out +
                                                8u * r->lex_emit + 4u * (overwritten + kept_off);
                    // INTERN data read bytes: Stock reads 4B only for idents + ints + decimal_block puncts + ~2 puncts/float_fixup
                    const uint64_t stock_rd_B = 4u * (ident_in + int_in + r->use_decimal_block_punct_toks + 2u * r->use_fixup_float_calls);
                    // Experiment 2A reads 2B rel16 for ALL offset tokens (100% of tokens to materialize data[])
                    const uint64_t exp2a_rd_B = 2u * (r->in_tok_total - non_off_out) + 8u * tile_spans;

                    fprintf(f3, "%s\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%.2f\t%llu\t%llu\t%llu\t%llu\t%llu\t%.2f\t%llu\t%llu\t%llu\t%.3f\t%.3f\t%+.1f\t%+.2f\t%.3f\t%.3f\t%.3f\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
                            r->name, (unsigned long long)r->in_tok_total, (unsigned long long)r->out_tok_total,
                            (unsigned long long)r->out16_entry_total, (unsigned long long)r->out16_entry_diff_file,
                            (unsigned long long)r->out16_entry_same_file_gt64k, (unsigned long long)r->out16_entry_src_switch,
                            (unsigned long long)r->out16_tile_single_base_fail, (unsigned long long)tile_spans,
                            (unsigned long long)r->tile_span_gt64k, (unsigned long long)r->tile_span_src_switch,
                            (double)(8u * tile_spans) / 1024.0, (unsigned long long)r->rewind_split_op,
                            (unsigned long long)ident_in, (unsigned long long)int_in,
                            (unsigned long long)overwritten, (unsigned long long)kept_off,
                            100.0 * (double)kept_off / (double)r->out_tok_total,
                            (unsigned long long)r->out_punct, (unsigned long long)r->out_str, (unsigned long long)r->out_spell,
                            (double)stock_wr_B / 1e6, (double)exp2a_wr_B / 1e6,
                            ((double)exp2a_wr_B - (double)stock_wr_B) / 1e3,
                            100.0 * ((double)exp2a_wr_B - (double)stock_wr_B) / (double)stock_wr_B,
                            (double)stock_rd_B / 1e6, (double)exp2a_rd_B / 1e6, (double)exp2b_wr_B / 1e6,
                            (unsigned long long)r->use_decimal_block_calls, (unsigned long long)r->use_decimal_block_punct_toks,
                            (unsigned long long)r->use_fixup_float_hits, (unsigned long long)r->use_pp_space_flag_punct_hits,
                            (unsigned long long)r->use_pp_spell_char_src_punct_reads,
                            (unsigned long long)(r->use_pp_resolve_inv_soff_punct + r->use_pp_case_e_punct_anchor),
                            (unsigned long long)r->use_restore_spelled_ints_toks);

                    const double ht = (double)r->handoff_tokens_total;
                    const uint64_t l1_6 = r->handoff_bkt_toks[0];
                    const uint64_t l1_24 = l1_6 + r->handoff_bkt_toks[1];
                    const uint64_t l1_48 = l1_24 + r->handoff_bkt_toks[2];
                    fprintf(f4, "%s\t%llu\t%.2f\t%llu\t%llu\t%.1f\t%llu\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%llu\n",
                            r->name, (unsigned long long)r->handoff_calls,
                            100.0 * (double)r->handoff_use_raw_toks / ht,
                            (unsigned long long)r->handoff_tokens_total,
                            (unsigned long long)r->handoff_max_seg_tokens,
                            (double)(6u * r->handoff_max_seg_tokens) / 1024.0,
                            (unsigned long long)r->handoff_max_tile_count,
                            100.0 * (double)l1_6 / ht, 100.0 * (double)l1_24 / ht, 100.0 * (double)l1_48 / ht,
                            100.0 * (double)r->handoff_bkt_toks[3] / ht,
                            100.0 * (double)r->handoff_bkt_toks[4] / ht,
                            100.0 * (double)r->handoff_bkt_toks[5] / ht,
                            (unsigned long long)r->handoff_bkt_calls[5]);

                    fprintf(f5, "%s", r->name);
                    for (uint32_t k = 0u; k <= 64u; k += 1u)
                    {
                        fprintf(f5, "\t%llu", (unsigned long long)r->ntok_hist[k]);
                    }
                    fprintf(f5, "\n");
                }
                fclose(f1);
                fclose(f2);
                fclose(f3);
                fclose(f4);
                fclose(f5);
            }
        }
    }
    return rc;
}
