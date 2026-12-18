// Disposable 1-pass dynamic census probe for #5276, #5245 (Part 2), and #5278 (C1 & C2).
// Zero effect on emitted .o bytes (verified by 100% SHA-256 parity across all 7 corpora).
#ifndef WF_CENSUS_5276_5245_5278_H
#define WF_CENSUS_5276_5245_5278_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct WfCensus5276
{
    // Part A (#5276): wf_lower_function_body_impl statement dispatch
    uint64_t stmt_total;
    uint64_t stmt_ident_total;
    uint64_t stmt_ident_label;
    uint64_t stmt_ident_typedef;
    uint64_t stmt_ident_typedef_lparen;
    uint64_t stmt_ident_typedef_lparen_star;
    uint64_t stmt_ident_typedef_lparen_ident;
    uint64_t stmt_ident_typedef_lparen_lparen;
    uint64_t stmt_ident_typedef_lparen_other;
    uint64_t stmt_ident_assign_fast;
    uint64_t stmt_ident_call_stmt; // IDENT ( ... ) ; (not typedef)
    uint64_t stmt_ident_expr_fallthrough;
    uint64_t stmt_rbrace;
    uint64_t stmt_if;
    uint64_t stmt_while;
    uint64_t stmt_lparen_void0;
    uint64_t stmt_lparen_other;
    uint64_t stmt_return;
    uint64_t stmt_decl_kw;
    uint64_t stmt_semi;
    uint64_t stmt_lbrace;
    uint64_t stmt_unary;
    uint64_t stmt_ctrl_warm;
    uint64_t stmt_after_checked;
    uint64_t stmt_after_255;

    // Statement sequence trace buffer (1 byte per statement: raw token kind, or 0x80|WF_TOK_IDENT if typedef)
    uint8_t* stmt_seq;
    size_t stmt_seq_len;
    size_t stmt_seq_cap;

    // Sample typedef+( contexts (up to 64 logged)
    uint32_t tdef_lp_samples;
    uint8_t tdef_lp_toks[64][8];

    // Part B2 (#5245 Part 2): IMM op IMM and unary IMM in wf_eval_expr
    uint64_t total_mops_emitted;
    uint64_t binop_total;
    uint64_t binop_assign_fast;
    uint64_t binop_assign_cold;
    uint64_t binop_alu_fast;
    uint64_t binop_cold_total;
    uint64_t binop_imm_imm_total;
    uint64_t binop_imm_imm_i32_cold;       // lv_ty==2 && rv_ty==2 -> folded in wf_expr_binop_io_cold
    uint64_t binop_imm_imm_i32_by_op[64];
    uint64_t binop_imm_imm_sub32_u32_slow; // plain int, max_sz<=2, not (2,2) -> wf_fold_const_binop_cold
    uint64_t binop_imm_imm_sub32_by_op[64];
    uint64_t binop_imm_imm_i64_unfolded;   // plain int, max_sz==3 -> NOT folded, emits runtime ops (#5309)
    uint64_t binop_imm_imm_i64_by_op[64];
    uint64_t binop_imm_imm_i64_mops;
    uint64_t binop_imm_imm_other;
    uint64_t binop_imm_imm_other_mops;
    uint64_t binop_imm_imm_i32_not_folded_mops; // e.g. /, % with i32/i32 falling past line 8489
    uint64_t binop_zero_id_add_sub_or_xor_sh;   // fast-path ALU with rv == IMM(0)
    uint64_t binop_one_id_mul;                  // fast-path/cold MUL with rv == IMM(1)
    uint64_t unary_cold_total;
    uint64_t unary_cold_imm_total;
    uint64_t unary_cold_imm_cast_folded;
    uint64_t unary_cold_imm_cast_unfolded;
    uint64_t unary_cold_imm_cast_unfolded_mops;
    uint64_t unary_cold_imm_lnot_folded;
    uint64_t unary_cold_imm_neg_not_32_folded;
    uint64_t unary_cold_imm_neg_not_64_unfolded;
    uint64_t unary_cold_imm_neg_not_64_mops;
    uint64_t unary_cold_imm_other;
    uint64_t unary_cold_imm_other_mops;

    // Part C1 (#5278): wf_eval_sizeof_size_cold & wf_infer_expr_type_cold
    uint64_t sizeof_total;
    uint64_t sizeof_str_fast;
    uint64_t sizeof_type_name;
    uint64_t sizeof_compound_lit;
    uint64_t sizeof_paren_expr;
    uint64_t sizeof_unary_expr;

    uint64_t infer_total;
    uint64_t infer_by_caller[4];         // 0=4621(comp), 1=4683(paren), 2=4800(unary), 3=11590(non-sizeof init)
    uint64_t infer_span_bucket[4];       // 0: ==1, 1: 2..3, 2: 4..7, 3: >=8
    uint64_t infer_caller_span[4][4];
    uint64_t infer_form[8];              // 0=ident, 1=deref_ident, 2=member(->/.), 3=subscript, 4=lit, 5=slow_short(<=7), 6=slow_long(>=8), 7=empty
    uint64_t infer_outer_rparen_calls;
    uint64_t infer_outer_rparen_short;   // span <= 7 when outer paren stripped
    uint64_t infer_deref_rparen_calls;
    uint64_t infer_deref_rparen_short;   // inner span <= 7 when deref paren stripped
    uint64_t infer_fast_done;
    uint64_t infer_slow_path;
    uint32_t cur_infer_caller;

    // Part C2 (#5278): wf_scan_addr_taken_cold
    uint64_t fn_total;
    uint64_t fn_body_toks;
    uint64_t fn_no_tile_amp;             // !tile->has_amp || body_start+2>=body_end
    uint64_t fn_mask_zero_skipped;       // tile->has_amp true, amp_mask[w0..w1] == 0
    uint64_t fn_scan_called;             // wf_scan_addr_taken_cold invoked
    uint64_t fn_zero_raw_amp;            // zero WF_TOK_AMP anywhere in function body
    uint64_t fn_only_bin_amp_skipped;    // had WF_TOK_AMP, all filtered by amp_mask -> skipped
    uint64_t fn_scan_zero_real_unary_amp;// wf_scan_addr_taken_cold called, 0 real unary & in body
    uint64_t fn_scan_nat_zero;           // wf_scan_addr_taken_cold called, fn_nat == 0
    uint64_t fn_scan_no_params_no_decls; // wf_scan_addr_taken_cold called, 0 params and 0 decl keywords/typedefs in body
    uint64_t fn_scan_only_past_end_bits; // wf_scan_addr_taken_cold called, every set bit had ai+1 >= body_end
    uint64_t scan_total_words;
    uint64_t scan_leading_zero_words;
    uint64_t scan_all_zero_words;
    uint64_t scan_nonzero_words;
    uint64_t scan_total_bits;
    uint64_t scan_bit_past_end;
    uint64_t scan_bit_is_bin_amp;
    uint64_t scan_bit_rparen_cast;
    uint64_t scan_bit_rparen_bin_and;
    uint64_t scan_bit_unary_pointee;     // &p->f or &p[i]
    uint64_t scan_bit_unary_real_ident;  // &x, &(x), &s.f
    uint64_t scan_bit_unary_non_ident;   // &*p, &(a+b), etc.
    uint64_t scan_total_marked_ids;
} WfCensus5276;

static WfCensus5276 g_c5276;

static inline void wf_c5276_push_stmt(uint8_t cls)
{
    if (g_c5276.stmt_seq_len >= g_c5276.stmt_seq_cap)
    {
        const size_t ncap = g_c5276.stmt_seq_cap == 0u ? (1u << 20) : (g_c5276.stmt_seq_cap * 2u);
        uint8_t* const nb = (uint8_t*)realloc(g_c5276.stmt_seq, ncap);
        if (nb != NULL)
        {
            g_c5276.stmt_seq = nb;
            g_c5276.stmt_seq_cap = ncap;
        }
        else
        {
            return;
        }
    }
    g_c5276.stmt_seq[g_c5276.stmt_seq_len++] = cls;
}

static inline uint32_t wf_c5276_span_bucket(uint32_t span)
{
    if (span <= 1u) return 0u;
    if (span <= 3u) return 1u;
    if (span <= 7u) return 2u;
    return 3u;
}

static void wf_c5276_dump(void)
{
    const char* const out_path = getenv("WF_CENSUS_OUT");
    const char* const seq_path = getenv("WF_STMT_SEQ");
    if (seq_path != NULL && seq_path[0] != '\0' && g_c5276.stmt_seq != NULL)
    {
        FILE* const sf = fopen(seq_path, "wb");
        if (sf != NULL)
        {
            (void)fwrite(g_c5276.stmt_seq, 1u, g_c5276.stmt_seq_len, sf);
            fclose(sf);
        }
    }
    if (out_path == NULL || out_path[0] == '\0')
    {
        return;
    }
    FILE* const f = fopen(out_path, "w");
    if (f == NULL)
    {
        return;
    }
    const WfCensus5276* const c = &g_c5276;
    fprintf(f, "=== PART_A_5276 ===\n");
    fprintf(f, "stmt_total\t%llu\n", (unsigned long long)c->stmt_total);
    fprintf(f, "stmt_ident_total\t%llu\n", (unsigned long long)c->stmt_ident_total);
    fprintf(f, "stmt_ident_label\t%llu\n", (unsigned long long)c->stmt_ident_label);
    fprintf(f, "stmt_ident_typedef\t%llu\n", (unsigned long long)c->stmt_ident_typedef);
    fprintf(f, "stmt_ident_typedef_lparen\t%llu\n", (unsigned long long)c->stmt_ident_typedef_lparen);
    fprintf(f, "stmt_ident_typedef_lparen_star\t%llu\n", (unsigned long long)c->stmt_ident_typedef_lparen_star);
    fprintf(f, "stmt_ident_typedef_lparen_ident\t%llu\n", (unsigned long long)c->stmt_ident_typedef_lparen_ident);
    fprintf(f, "stmt_ident_typedef_lparen_lparen\t%llu\n", (unsigned long long)c->stmt_ident_typedef_lparen_lparen);
    fprintf(f, "stmt_ident_typedef_lparen_other\t%llu\n", (unsigned long long)c->stmt_ident_typedef_lparen_other);
    fprintf(f, "stmt_ident_assign_fast\t%llu\n", (unsigned long long)c->stmt_ident_assign_fast);
    fprintf(f, "stmt_ident_call_stmt\t%llu\n", (unsigned long long)c->stmt_ident_call_stmt);
    fprintf(f, "stmt_ident_expr_fallthrough\t%llu\n", (unsigned long long)c->stmt_ident_expr_fallthrough);
    fprintf(f, "stmt_rbrace\t%llu\n", (unsigned long long)c->stmt_rbrace);
    fprintf(f, "stmt_if\t%llu\n", (unsigned long long)c->stmt_if);
    fprintf(f, "stmt_while\t%llu\n", (unsigned long long)c->stmt_while);
    fprintf(f, "stmt_lparen_void0\t%llu\n", (unsigned long long)c->stmt_lparen_void0);
    fprintf(f, "stmt_lparen_other\t%llu\n", (unsigned long long)c->stmt_lparen_other);
    fprintf(f, "stmt_return\t%llu\n", (unsigned long long)c->stmt_return);
    fprintf(f, "stmt_decl_kw\t%llu\n", (unsigned long long)c->stmt_decl_kw);
    fprintf(f, "stmt_semi\t%llu\n", (unsigned long long)c->stmt_semi);
    fprintf(f, "stmt_lbrace\t%llu\n", (unsigned long long)c->stmt_lbrace);
    fprintf(f, "stmt_unary\t%llu\n", (unsigned long long)c->stmt_unary);
    fprintf(f, "stmt_ctrl_warm\t%llu\n", (unsigned long long)c->stmt_ctrl_warm);
    fprintf(f, "stmt_after_checked\t%llu\n", (unsigned long long)c->stmt_after_checked);
    fprintf(f, "stmt_after_255\t%llu\n", (unsigned long long)c->stmt_after_255);
    fprintf(f, "stmt_seq_len\t%zu\n", c->stmt_seq_len);
    for (uint32_t s = 0u; s < c->tdef_lp_samples; s += 1u)
    {
        fprintf(f, "tdef_lp_sample_%u\t%u,%u,%u,%u,%u,%u,%u,%u\n", s,
                c->tdef_lp_toks[s][0], c->tdef_lp_toks[s][1], c->tdef_lp_toks[s][2], c->tdef_lp_toks[s][3],
                c->tdef_lp_toks[s][4], c->tdef_lp_toks[s][5], c->tdef_lp_toks[s][6], c->tdef_lp_toks[s][7]);
    }

    fprintf(f, "=== PART_B2_5245 ===\n");
    fprintf(f, "total_mops_emitted\t%llu\n", (unsigned long long)c->total_mops_emitted);
    fprintf(f, "binop_total\t%llu\n", (unsigned long long)c->binop_total);
    fprintf(f, "binop_assign_fast\t%llu\n", (unsigned long long)c->binop_assign_fast);
    fprintf(f, "binop_assign_cold\t%llu\n", (unsigned long long)c->binop_assign_cold);
    fprintf(f, "binop_alu_fast\t%llu\n", (unsigned long long)c->binop_alu_fast);
    fprintf(f, "binop_cold_total\t%llu\n", (unsigned long long)c->binop_cold_total);
    fprintf(f, "binop_imm_imm_total\t%llu\n", (unsigned long long)c->binop_imm_imm_total);
    fprintf(f, "binop_imm_imm_i32_cold\t%llu\n", (unsigned long long)c->binop_imm_imm_i32_cold);
    fprintf(f, "binop_imm_imm_sub32_u32_slow\t%llu\n", (unsigned long long)c->binop_imm_imm_sub32_u32_slow);
    fprintf(f, "binop_imm_imm_i64_unfolded\t%llu\n", (unsigned long long)c->binop_imm_imm_i64_unfolded);
    fprintf(f, "binop_imm_imm_i64_mops\t%llu\n", (unsigned long long)c->binop_imm_imm_i64_mops);
    fprintf(f, "binop_imm_imm_other\t%llu\n", (unsigned long long)c->binop_imm_imm_other);
    fprintf(f, "binop_imm_imm_other_mops\t%llu\n", (unsigned long long)c->binop_imm_imm_other_mops);
    fprintf(f, "binop_imm_imm_i32_not_folded_mops\t%llu\n", (unsigned long long)c->binop_imm_imm_i32_not_folded_mops);
    fprintf(f, "binop_zero_id_add_sub_or_xor_sh\t%llu\n", (unsigned long long)c->binop_zero_id_add_sub_or_xor_sh);
    fprintf(f, "binop_one_id_mul\t%llu\n", (unsigned long long)c->binop_one_id_mul);
    for (uint32_t op = 0u; op < 64u; op += 1u)
    {
        if (c->binop_imm_imm_i32_by_op[op] || c->binop_imm_imm_sub32_by_op[op] || c->binop_imm_imm_i64_by_op[op])
        {
            fprintf(f, "imm_imm_op_%u\ti32=%llu\tsub32=%llu\ti64=%llu\n", op,
                    (unsigned long long)c->binop_imm_imm_i32_by_op[op],
                    (unsigned long long)c->binop_imm_imm_sub32_by_op[op],
                    (unsigned long long)c->binop_imm_imm_i64_by_op[op]);
        }
    }
    fprintf(f, "unary_cold_total\t%llu\n", (unsigned long long)c->unary_cold_total);
    fprintf(f, "unary_cold_imm_total\t%llu\n", (unsigned long long)c->unary_cold_imm_total);
    fprintf(f, "unary_cold_imm_cast_folded\t%llu\n", (unsigned long long)c->unary_cold_imm_cast_folded);
    fprintf(f, "unary_cold_imm_cast_unfolded\t%llu\n", (unsigned long long)c->unary_cold_imm_cast_unfolded);
    fprintf(f, "unary_cold_imm_cast_unfolded_mops\t%llu\n", (unsigned long long)c->unary_cold_imm_cast_unfolded_mops);
    fprintf(f, "unary_cold_imm_lnot_folded\t%llu\n", (unsigned long long)c->unary_cold_imm_lnot_folded);
    fprintf(f, "unary_cold_imm_neg_not_32_folded\t%llu\n", (unsigned long long)c->unary_cold_imm_neg_not_32_folded);
    fprintf(f, "unary_cold_imm_neg_not_64_unfolded\t%llu\n", (unsigned long long)c->unary_cold_imm_neg_not_64_unfolded);
    fprintf(f, "unary_cold_imm_neg_not_64_mops\t%llu\n", (unsigned long long)c->unary_cold_imm_neg_not_64_mops);
    fprintf(f, "unary_cold_imm_other\t%llu\n", (unsigned long long)c->unary_cold_imm_other);
    fprintf(f, "unary_cold_imm_other_mops\t%llu\n", (unsigned long long)c->unary_cold_imm_other_mops);

    fprintf(f, "=== PART_C1_5278_SIZEOF ===\n");
    fprintf(f, "sizeof_total\t%llu\n", (unsigned long long)c->sizeof_total);
    fprintf(f, "sizeof_str_fast\t%llu\n", (unsigned long long)c->sizeof_str_fast);
    fprintf(f, "sizeof_type_name\t%llu\n", (unsigned long long)c->sizeof_type_name);
    fprintf(f, "sizeof_compound_lit\t%llu\n", (unsigned long long)c->sizeof_compound_lit);
    fprintf(f, "sizeof_paren_expr\t%llu\n", (unsigned long long)c->sizeof_paren_expr);
    fprintf(f, "sizeof_unary_expr\t%llu\n", (unsigned long long)c->sizeof_unary_expr);
    fprintf(f, "infer_total\t%llu\n", (unsigned long long)c->infer_total);
    fprintf(f, "infer_caller_4621_comp\t%llu\n", (unsigned long long)c->infer_by_caller[0]);
    fprintf(f, "infer_caller_4683_paren\t%llu\n", (unsigned long long)c->infer_by_caller[1]);
    fprintf(f, "infer_caller_4800_unary\t%llu\n", (unsigned long long)c->infer_by_caller[2]);
    fprintf(f, "infer_caller_11590_init\t%llu\n", (unsigned long long)c->infer_by_caller[3]);
    fprintf(f, "infer_span_eq1\t%llu\n", (unsigned long long)c->infer_span_bucket[0]);
    fprintf(f, "infer_span_2_3\t%llu\n", (unsigned long long)c->infer_span_bucket[1]);
    fprintf(f, "infer_span_4_7\t%llu\n", (unsigned long long)c->infer_span_bucket[2]);
    fprintf(f, "infer_span_ge8\t%llu\n", (unsigned long long)c->infer_span_bucket[3]);
    for (uint32_t k = 0u; k < 4u; k += 1u)
    {
        fprintf(f, "infer_c%u_spans\teq1=%llu\t2_3=%llu\t4_7=%llu\tge8=%llu\n", k,
                (unsigned long long)c->infer_caller_span[k][0],
                (unsigned long long)c->infer_caller_span[k][1],
                (unsigned long long)c->infer_caller_span[k][2],
                (unsigned long long)c->infer_caller_span[k][3]);
    }
    fprintf(f, "infer_form_ident\t%llu\n", (unsigned long long)c->infer_form[0]);
    fprintf(f, "infer_form_deref_ident\t%llu\n", (unsigned long long)c->infer_form[1]);
    fprintf(f, "infer_form_member\t%llu\n", (unsigned long long)c->infer_form[2]);
    fprintf(f, "infer_form_subscript\t%llu\n", (unsigned long long)c->infer_form[3]);
    fprintf(f, "infer_form_literal\t%llu\n", (unsigned long long)c->infer_form[4]);
    fprintf(f, "infer_form_slow_short_le7\t%llu\n", (unsigned long long)c->infer_form[5]);
    fprintf(f, "infer_form_slow_long_ge8\t%llu\n", (unsigned long long)c->infer_form[6]);
    fprintf(f, "infer_form_empty\t%llu\n", (unsigned long long)c->infer_form[7]);
    fprintf(f, "infer_outer_rparen_calls\t%llu\n", (unsigned long long)c->infer_outer_rparen_calls);
    fprintf(f, "infer_outer_rparen_short_le7\t%llu\n", (unsigned long long)c->infer_outer_rparen_short);
    fprintf(f, "infer_deref_rparen_calls\t%llu\n", (unsigned long long)c->infer_deref_rparen_calls);
    fprintf(f, "infer_deref_rparen_short_le7\t%llu\n", (unsigned long long)c->infer_deref_rparen_short);
    fprintf(f, "infer_fast_done\t%llu\n", (unsigned long long)c->infer_fast_done);
    fprintf(f, "infer_slow_path\t%llu\n", (unsigned long long)c->infer_slow_path);

    fprintf(f, "=== PART_C2_5278_ADDR ===\n");
    fprintf(f, "fn_total\t%llu\n", (unsigned long long)c->fn_total);
    fprintf(f, "fn_body_toks\t%llu\n", (unsigned long long)c->fn_body_toks);
    fprintf(f, "fn_no_tile_amp\t%llu\n", (unsigned long long)c->fn_no_tile_amp);
    fprintf(f, "fn_mask_zero_skipped\t%llu\n", (unsigned long long)c->fn_mask_zero_skipped);
    fprintf(f, "fn_scan_called\t%llu\n", (unsigned long long)c->fn_scan_called);
    fprintf(f, "fn_zero_raw_amp\t%llu\n", (unsigned long long)c->fn_zero_raw_amp);
    fprintf(f, "fn_only_bin_amp_skipped\t%llu\n", (unsigned long long)c->fn_only_bin_amp_skipped);
    fprintf(f, "fn_scan_zero_real_unary_amp\t%llu\n", (unsigned long long)c->fn_scan_zero_real_unary_amp);
    fprintf(f, "fn_scan_nat_zero\t%llu\n", (unsigned long long)c->fn_scan_nat_zero);
    fprintf(f, "fn_scan_no_params_no_decls\t%llu\n", (unsigned long long)c->fn_scan_no_params_no_decls);
    fprintf(f, "fn_scan_only_past_end_bits\t%llu\n", (unsigned long long)c->fn_scan_only_past_end_bits);
    fprintf(f, "scan_total_words\t%llu\n", (unsigned long long)c->scan_total_words);
    fprintf(f, "scan_leading_zero_words\t%llu\n", (unsigned long long)c->scan_leading_zero_words);
    fprintf(f, "scan_all_zero_words\t%llu\n", (unsigned long long)c->scan_all_zero_words);
    fprintf(f, "scan_nonzero_words\t%llu\n", (unsigned long long)c->scan_nonzero_words);
    fprintf(f, "scan_total_bits\t%llu\n", (unsigned long long)c->scan_total_bits);
    fprintf(f, "scan_bit_past_end\t%llu\n", (unsigned long long)c->scan_bit_past_end);
    fprintf(f, "scan_bit_is_bin_amp\t%llu\n", (unsigned long long)c->scan_bit_is_bin_amp);
    fprintf(f, "scan_bit_rparen_cast\t%llu\n", (unsigned long long)c->scan_bit_rparen_cast);
    fprintf(f, "scan_bit_rparen_bin_and\t%llu\n", (unsigned long long)c->scan_bit_rparen_bin_and);
    fprintf(f, "scan_bit_unary_pointee\t%llu\n", (unsigned long long)c->scan_bit_unary_pointee);
    fprintf(f, "scan_bit_unary_real_ident\t%llu\n", (unsigned long long)c->scan_bit_unary_real_ident);
    fprintf(f, "scan_bit_unary_non_ident\t%llu\n", (unsigned long long)c->scan_bit_unary_non_ident);
    fprintf(f, "scan_total_marked_ids\t%llu\n", (unsigned long long)c->scan_total_marked_ids);
    fclose(f);
}

#endif
