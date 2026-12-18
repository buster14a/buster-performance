#ifndef BUSTER_PROBE_5489_H
#define BUSTER_PROBE_5489_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define P5489_MAX_MAC 32768u

enum
{
    P5489_USE_0 = 0,
    P5489_USE_1 = 1,
    P5489_USE_2 = 2,
    P5489_USE_3_7 = 3,
    P5489_USE_8_31 = 4,
    P5489_USE_32P = 5,
    P5489_USE_BUCKETS = 6
};

typedef struct P5489State P5489State;
struct P5489State
{
    uint64_t units_compiled;
    uint32_t in_pp_depth;

    /* Per-mid active state for current unit */
    uint8_t mid_flags[P5489_MAX_MAC]; /* b0=lazy_parsed, b1=in_pp, b2=batch_hit, b3=did_tmpl, b4=tmpl_complex, b5=tmpl_clean, b6=tmpl_xlist, b7=has_bs */
    uint8_t mid_kind[P5489_MAX_MAC];  /* 1=EMPTY, 2=SINGLE, 3=OBJECT, 4=FUNC */
    uint32_t mid_raw_len[P5489_MAX_MAC];
    uint32_t mid_ntok[P5489_MAX_MAC];
    uint32_t mid_uses[P5489_MAX_MAC];
    uint32_t mid_uses_pp[P5489_MAX_MAC];
    uint32_t mid_tmpl_cnt[P5489_MAX_MAC];
    uint8_t mid_touched_pp[P5489_MAX_MAC];
    uint32_t mid_hi;

    /* 2(a): Lazy parse & template compile taxonomy */
    uint64_t lazy_defined_total;
    uint64_t lazy_parsed_total;
    uint64_t lazy_parsed_in_pp;
    uint64_t lazy_parsed_in_lex;
    uint64_t lazy_parsed_batch_hit;
    uint64_t lazy_parsed_has_bs;
    uint64_t lazy_parsed_raw_bytes;
    uint64_t lazy_parsed_ntok;
    uint64_t lazy_kind_cnt[8]; /* by mac_kind */

    /* Histograms flushed per-mid at unit end or redefine */
    uint64_t hist_all_lazy_cnt[P5489_USE_BUCKETS];
    uint64_t hist_all_lazy_bytes[P5489_USE_BUCKETS];
    uint64_t hist_all_lazy_ntok[P5489_USE_BUCKETS];
    uint64_t hist_pp_lazy_cnt[P5489_USE_BUCKETS];
    uint64_t hist_pp_lazy_bytes[P5489_USE_BUCKETS];
    uint64_t hist_pp_lazy_ntok[P5489_USE_BUCKETS];
    uint64_t hist_pp_lazy_func_cnt[P5489_USE_BUCKETS];
    uint64_t hist_pp_lazy_obj_cnt[P5489_USE_BUCKETS];
    uint64_t hist_pp_lazy_single_cnt[P5489_USE_BUCKETS];
    uint64_t hist_pp_lazy_empty_cnt[P5489_USE_BUCKETS];
    uint64_t hist_lazy_plus_tmpl_cnt[P5489_USE_BUCKETS];
    uint64_t hist_lazy_plus_tmpl_bytes[P5489_USE_BUCKETS];
    uint64_t hist_lazy_plus_tmpl_ntok[P5489_USE_BUCKETS];
    uint64_t hist_lazy_plus_clean_cnt[P5489_USE_BUCKETS];
    uint64_t hist_lazy_plus_complex_cnt[P5489_USE_BUCKETS];
    uint64_t hist_lazy_plus_xlist_cnt[P5489_USE_BUCKETS];

    /* Template compilation & revalidation churn */
    uint64_t tmpl_compile_total;
    uint64_t tmpl_compile_in_pp;
    uint64_t tmpl_compile_batch_hit;
    uint64_t tmpl_compile_clean;
    uint64_t tmpl_compile_complex;
    uint64_t tmpl_compile_xlist_cm8;
    uint64_t tmpl_compile_oversize_cm8;
    uint64_t tmpl_recompile_calls; /* mac->cached_mode was already != 0 */
    uint64_t tmpl_reval_calls;
    uint64_t tmpl_reval_ok;
    uint64_t tmpl_reval_fail_pdep_max;
    uint64_t tmpl_reval_fail_ver_mismatch;
    uint64_t tmpl_reval_dep_checks;

    /* 2(b): wf_pp_collect_args_soa taxonomy */
    uint64_t ca_calls;
    uint64_t ca_from_body;      /* src_is_body == true (xlist / nested) */
    uint64_t ca_from_raw;       /* src_is_body == false (top-level tile) */
    uint64_t ca_variadic;
    uint64_t ca_arity_fail;
    uint64_t ca_unclosed;
    uint64_t ca_param_hist[9];  /* 0,1,2,3,4,5,6,7,8+ */
    uint64_t ca_argc_hist[9];   /* 0,1,2,3,4,5,6,7,8+ */
    uint64_t ca_span_hist[9];   /* 0, 1, 2..4, 5..8, 9..16, 17..32, 33..63, 64..127, 128+ */
    uint64_t ca_arglen_hist[8]; /* 0, 1, 2, 3..4, 5..8, 9..16, 17..63, 64+ */
    uint64_t ca_arg_total;
    uint64_t ca_span_toks_sum;
    uint64_t ca_fast_path_taken;
    uint64_t ca_scalar_path_taken;
    uint64_t ca_scalar_reason_gt64;
    uint64_t ca_scalar_reason_lp_only;
    uint64_t ca_scalar_reason_id_only_raw;
    uint64_t ca_scalar_reason_id_only_body;
    uint64_t ca_scalar_reason_lp_and_id;
    uint64_t ca_fast_cb_iters;
    uint64_t ca_scalar_ev_iters;
    uint64_t ca_scalar_ev_lp;
    uint64_t ca_scalar_ev_rp;
    uint64_t ca_scalar_ev_cm;
    uint64_t ca_scalar_ev_id_mac;
    uint64_t ca_scalar_ev_id_nonmac;
    uint64_t ca_maxdp_hist[6]; /* 1, 2, 3, 4, 5+, unclosed */
    /* AVX-512 64-tok branchless extraction feasibility buckets */
    uint64_t ca_avx_fits64_flat_nomac;    /* span < 64 && max_dp == 1 && mac_mask == 0 */
    uint64_t ca_avx_fits64_flat_withmac;  /* span < 64 && max_dp == 1 && mac_mask != 0 */
    uint64_t ca_avx_fits64_nested;        /* span < 64 && max_dp >= 2 */
    uint64_t ca_avx_gt64;                 /* span >= 64 */
    uint64_t ca_avx_ev_in_fits64_flat_nomac;
    uint64_t ca_avx_ev_in_fits64_flat_withmac;
    uint64_t ca_avx_ev_in_fits64_nested;
    uint64_t ca_avx_ev_in_gt64;

    /* Nested active macro depth histogram */
    uint64_t exec_active_depth_hist[6]; /* 0, 1, 2, 3, 4, 5+ */

    /* 2(c): Complete Bucket (d) stop & internal operation taxonomy */
    uint64_t stop_tag1_6_total; /* Bucket (c) fast stops for cross-check */
    uint64_t stop_tag7_calls;
    uint64_t stop_tag7_burst4_plain;
    uint64_t stop_tag7_burst4_tag2;
    uint64_t stop_tag7_scalar_1;
    uint64_t stop_tag7_gap_single;
    uint64_t stop_tag7_gap_empty;
    uint64_t stop_tag7_gap_lit;
    uint64_t stop_tag7_fallthrough;
    uint64_t stop_tag8_calls;
    uint64_t stop_tag8_hit_1p;
    uint64_t stop_tag8_hit_2p;
    uint64_t stop_tag8_hit_gt16;
    uint64_t stop_tag8_hit_mac_arg;
    uint64_t stop_tag8_fallthrough;
    uint64_t stop_tag8_out_toks;
    uint64_t stop_slow_calls;
    uint64_t stop_slow_mid0;
    uint64_t stop_slow_spilled_direct;
    uint64_t stop_slow_soa_ok;
    uint64_t stop_slow_defer_raw;
    uint64_t stop_slow_prosser;
    uint64_t stop_slow_prosser_defer;
    uint64_t stop_slow_prosser_in_toks;
    uint64_t stop_slow_prosser_out_toks;

    /* Top-level & nested exec_mac_soa outcomes [0]=top, [1]=nested */
    uint64_t em_empty[2];
    uint64_t em_single[2];
    uint64_t em_dyn[2];
    uint64_t em_func_nocall[2];
    uint64_t em_func_empty[2];
    uint64_t em_cm5_obj[2];
    uint64_t em_cm5_func[2];
    uint64_t em_cm4_empty[2];
    uint64_t em_cm7_obj[2];
    uint64_t em_cm7_fast[2];
    uint64_t em_cm7_fast_bc_ops;
    uint64_t em_cm7_fast_bc_lit;
    uint64_t em_cm7_fast_bc_arg;
    uint64_t em_cm7_fast_out_toks;
    uint64_t em_cm7_slow[2];
    uint64_t em_cm7_slow_out_toks;
    uint64_t em_cm38_xobj[2];
    uint64_t em_cm38_xobj_out_toks;
    uint64_t em_cm38_xfunc1[2];
    uint64_t em_cm38_xfunc1_out_toks;

    /* Why exec_mac_soa returned UINT32_MAX (top-level only, driving Prosser fallback!) */
    uint64_t fb_active_limit;
    uint64_t fb_active_id;
    uint64_t fb_single_chain;
    uint64_t fb_plan_active_overlap;
    uint64_t fb_cm4_arity_or_mac;
    uint64_t fb_cm7_arity;
    uint64_t fb_cm7_fast_fail;
    uint64_t fb_cm7_slow_fail;
    uint64_t fb_cm38_xobj_fail;
    uint64_t fb_cm38_xfunc1_fail;
    uint64_t fb_cm38_unhandled;
    uint64_t fb_other;

    /* Inside wf_pp_exec_tmpl_slow_cold */
    uint64_t ts_calls;
    uint64_t ts_obj;
    uint64_t ts_prescan_only; /* prescan_mask != 0, no paste/str/dyn/call_obj/param_call */
    uint64_t ts_has_paste;
    uint64_t ts_has_str;
    uint64_t ts_has_dyn;
    uint64_t ts_has_call_obj;
    uint64_t ts_has_param_call;
    uint64_t ts_expand_range_calls;
    uint64_t ts_bc_paste_calls;
    uint64_t ts_bc_str_raw;
    uint64_t ts_bc_str_exp;
    uint64_t ts_bc_dyn;
    uint64_t ts_bc_call_obj;
    uint64_t ts_rollback;

    /* Paste / stringify / hide-set / stream / xlist / defer / spill strictly in WF_STG_PP */
    uint64_t pp_paste_fast_calls;
    uint64_t pp_paste_fast_ok;
    uint64_t pp_paste_cold_calls;
    uint64_t pp_str_soa_calls;
    uint64_t pp_str_cold_calls;
    uint64_t pp_stream_calls;
    uint64_t pp_stream_deep_calls;
    uint64_t lex_stream_calls;
    uint64_t pp_hs_union_add;
    uint64_t pp_hs_union_two;
    uint64_t pp_hs_intersect_add;
    uint64_t pp_xlist_calls;
    uint64_t pp_xlist_fallback_range;
    uint64_t pp_xlist_rows;
    uint64_t pp_xlist_rows_fast;
    uint64_t pp_xlist_rows_slow;
    uint64_t pp_xlist1_calls;
    uint64_t pp_finish_defer_calls;
    uint64_t pp_spill_run_calls;
    uint64_t pp_spill_run_toks;
    uint64_t pp_emit_spill_calls;

    /* 2(d): Working-set & memory footprint peaks/sums across units */
    uint64_t mem_max_macro_count;
    uint64_t mem_max_ident_count;
    uint64_t mem_max_pp_tok_used;
    uint64_t mem_max_pp_tmpl_used;
    uint64_t mem_max_pp_bc_used;
    uint64_t mem_max_pp_pdep_used;
    uint64_t mem_max_pp_hs_used;
    uint64_t mem_max_pp_spill_tail;
    uint64_t mem_sum_distinct_mids_pp;
    uint64_t mem_max_distinct_mids_pp;
    uint64_t mem_max_mid_span_pp;
};

static P5489State g_p5489;

static inline uint32_t p5489_use_bucket(uint32_t u)
{
    if (u == 0u) return P5489_USE_0;
    if (u == 1u) return P5489_USE_1;
    if (u == 2u) return P5489_USE_2;
    if (u <= 7u) return P5489_USE_3_7;
    if (u <= 31u) return P5489_USE_8_31;
    return P5489_USE_32P;
}

static inline void p5489_flush_mid(uint32_t mid)
{
    if (mid == 0u || mid >= P5489_MAX_MAC) return;
    const uint8_t fl = g_p5489.mid_flags[mid];
    if ((fl & 1u) != 0u)
    {
        const uint32_t b = p5489_use_bucket(g_p5489.mid_uses[mid]);
        const uint32_t rl = g_p5489.mid_raw_len[mid];
        const uint32_t nt = g_p5489.mid_ntok[mid];
        g_p5489.hist_all_lazy_cnt[b] += 1u;
        g_p5489.hist_all_lazy_bytes[b] += rl;
        g_p5489.hist_all_lazy_ntok[b] += nt;
        if ((fl & 2u) != 0u)
        {
            g_p5489.hist_pp_lazy_cnt[b] += 1u;
            g_p5489.hist_pp_lazy_bytes[b] += rl;
            g_p5489.hist_pp_lazy_ntok[b] += nt;
            const uint8_t mk = g_p5489.mid_kind[mid];
            if (mk == 4u) g_p5489.hist_pp_lazy_func_cnt[b] += 1u;
            else if (mk == 3u) g_p5489.hist_pp_lazy_obj_cnt[b] += 1u;
            else if (mk == 2u) g_p5489.hist_pp_lazy_single_cnt[b] += 1u;
            else if (mk == 1u) g_p5489.hist_pp_lazy_empty_cnt[b] += 1u;
        }
        if ((fl & 8u) != 0u)
        {
            g_p5489.hist_lazy_plus_tmpl_cnt[b] += 1u;
            g_p5489.hist_lazy_plus_tmpl_bytes[b] += rl;
            g_p5489.hist_lazy_plus_tmpl_ntok[b] += nt;
            if ((fl & 32u) != 0u) g_p5489.hist_lazy_plus_clean_cnt[b] += 1u;
            if ((fl & 16u) != 0u) g_p5489.hist_lazy_plus_complex_cnt[b] += 1u;
            if ((fl & 64u) != 0u) g_p5489.hist_lazy_plus_xlist_cnt[b] += 1u;
        }
    }
    g_p5489.mid_flags[mid] = 0u;
    g_p5489.mid_kind[mid] = 0u;
    g_p5489.mid_raw_len[mid] = 0u;
    g_p5489.mid_ntok[mid] = 0u;
    g_p5489.mid_uses[mid] = 0u;
    g_p5489.mid_uses_pp[mid] = 0u;
    g_p5489.mid_tmpl_cnt[mid] = 0u;
}

static inline void p5489_flush_unit(const WfEngine* eng)
{
    uint32_t dist_pp = 0u;
    uint32_t min_mid = P5489_MAX_MAC;
    uint32_t max_mid = 0u;
    const uint32_t lim = g_p5489.mid_hi < P5489_MAX_MAC ? g_p5489.mid_hi : P5489_MAX_MAC;
    for (uint32_t m = 1u; m < lim; m += 1u)
    {
        if (g_p5489.mid_touched_pp[m])
        {
            dist_pp += 1u;
            if (m < min_mid) min_mid = m;
            if (m > max_mid) max_mid = m;
            g_p5489.mid_touched_pp[m] = 0u;
        }
        if (g_p5489.mid_flags[m] != 0u)
        {
            p5489_flush_mid(m);
        }
    }
    g_p5489.mid_hi = 1u;
    g_p5489.mem_sum_distinct_mids_pp += dist_pp;
    if (dist_pp > g_p5489.mem_max_distinct_mids_pp) g_p5489.mem_max_distinct_mids_pp = dist_pp;
    if (dist_pp > 0u && (max_mid - min_mid) > g_p5489.mem_max_mid_span_pp) g_p5489.mem_max_mid_span_pp = (max_mid - min_mid);
    if (eng != NULL)
    {
        if (eng->macro_count > g_p5489.mem_max_macro_count) g_p5489.mem_max_macro_count = eng->macro_count;
        if (eng->ident_count > g_p5489.mem_max_ident_count) g_p5489.mem_max_ident_count = eng->ident_count;
        if (eng->pp_tok_used > g_p5489.mem_max_pp_tok_used) g_p5489.mem_max_pp_tok_used = eng->pp_tok_used;
        if (eng->pp_tmpl_used > g_p5489.mem_max_pp_tmpl_used) g_p5489.mem_max_pp_tmpl_used = eng->pp_tmpl_used;
        if (eng->pp_bc_used > g_p5489.mem_max_pp_bc_used) g_p5489.mem_max_pp_bc_used = eng->pp_bc_used;
        if (eng->pp_plan_dep_used > g_p5489.mem_max_pp_pdep_used) g_p5489.mem_max_pp_pdep_used = eng->pp_plan_dep_used;
        if (eng->pp_hs_used > g_p5489.mem_max_pp_hs_used) g_p5489.mem_max_pp_hs_used = eng->pp_hs_used;
        if (eng->pp_spill_tail > g_p5489.mem_max_pp_spill_tail) g_p5489.mem_max_pp_spill_tail = eng->pp_spill_tail;
    }
}

static inline void p5489_note_use(uint32_t mid)
{
    if (mid > 0u && mid < P5489_MAX_MAC)
    {
        if (mid + 1u > g_p5489.mid_hi) g_p5489.mid_hi = mid + 1u;
        g_p5489.mid_uses[mid] += 1u;
        if (g_p5489.in_pp_depth > 0u)
        {
            g_p5489.mid_uses_pp[mid] += 1u;
            g_p5489.mid_touched_pp[mid] = 1u;
        }
    }
}

static inline uint32_t p5489_span_bucket(uint32_t n)
{
    if (n == 0u) return 0u;
    if (n == 1u) return 1u;
    if (n <= 4u) return 2u;
    if (n <= 8u) return 3u;
    if (n <= 16u) return 4u;
    if (n <= 32u) return 5u;
    if (n <= 63u) return 6u;
    if (n <= 127u) return 7u;
    return 8u;
}

static inline uint32_t p5489_arglen_bucket(uint32_t n)
{
    if (n == 0u) return 0u;
    if (n == 1u) return 1u;
    if (n == 2u) return 2u;
    if (n <= 4u) return 3u;
    if (n <= 8u) return 4u;
    if (n <= 16u) return 5u;
    if (n <= 63u) return 6u;
    return 7u;
}

static void p5489_dump(const WfEngine* eng, const char* path)
{
    p5489_flush_unit(eng);
    if (path == NULL || path[0] == '\0') return;
    FILE* f = fopen(path, "w");
    if (f == NULL) return;
    const P5489State* s = &g_p5489;
    fprintf(f, "units_compiled\t%llu\n", (unsigned long long)s->units_compiled);

    fprintf(f, "lazy_defined_total\t%llu\n", (unsigned long long)s->lazy_defined_total);
    fprintf(f, "lazy_parsed_total\t%llu\n", (unsigned long long)s->lazy_parsed_total);
    fprintf(f, "lazy_parsed_in_pp\t%llu\n", (unsigned long long)s->lazy_parsed_in_pp);
    fprintf(f, "lazy_parsed_in_lex\t%llu\n", (unsigned long long)s->lazy_parsed_in_lex);
    fprintf(f, "lazy_parsed_batch_hit\t%llu\n", (unsigned long long)s->lazy_parsed_batch_hit);
    fprintf(f, "lazy_parsed_has_bs\t%llu\n", (unsigned long long)s->lazy_parsed_has_bs);
    fprintf(f, "lazy_parsed_raw_bytes\t%llu\n", (unsigned long long)s->lazy_parsed_raw_bytes);
    fprintf(f, "lazy_parsed_ntok\t%llu\n", (unsigned long long)s->lazy_parsed_ntok);
    fprintf(f, "lazy_kind_empty\t%llu\n", (unsigned long long)s->lazy_kind_cnt[1]);
    fprintf(f, "lazy_kind_single\t%llu\n", (unsigned long long)s->lazy_kind_cnt[2]);
    fprintf(f, "lazy_kind_object\t%llu\n", (unsigned long long)s->lazy_kind_cnt[3]);
    fprintf(f, "lazy_kind_func\t%llu\n", (unsigned long long)s->lazy_kind_cnt[4]);

    const char* ub[P5489_USE_BUCKETS] = { "U0", "U1", "U2", "U3_7", "U8_31", "U32P" };
    for (uint32_t i = 0u; i < P5489_USE_BUCKETS; i += 1u)
    {
        fprintf(f, "hist_all_lazy_cnt_%s\t%llu\n", ub[i], (unsigned long long)s->hist_all_lazy_cnt[i]);
        fprintf(f, "hist_all_lazy_bytes_%s\t%llu\n", ub[i], (unsigned long long)s->hist_all_lazy_bytes[i]);
        fprintf(f, "hist_all_lazy_ntok_%s\t%llu\n", ub[i], (unsigned long long)s->hist_all_lazy_ntok[i]);
        fprintf(f, "hist_pp_lazy_cnt_%s\t%llu\n", ub[i], (unsigned long long)s->hist_pp_lazy_cnt[i]);
        fprintf(f, "hist_pp_lazy_bytes_%s\t%llu\n", ub[i], (unsigned long long)s->hist_pp_lazy_bytes[i]);
        fprintf(f, "hist_pp_lazy_ntok_%s\t%llu\n", ub[i], (unsigned long long)s->hist_pp_lazy_ntok[i]);
        fprintf(f, "hist_pp_lazy_func_%s\t%llu\n", ub[i], (unsigned long long)s->hist_pp_lazy_func_cnt[i]);
        fprintf(f, "hist_pp_lazy_obj_%s\t%llu\n", ub[i], (unsigned long long)s->hist_pp_lazy_obj_cnt[i]);
        fprintf(f, "hist_pp_lazy_single_%s\t%llu\n", ub[i], (unsigned long long)s->hist_pp_lazy_single_cnt[i]);
        fprintf(f, "hist_pp_lazy_empty_%s\t%llu\n", ub[i], (unsigned long long)s->hist_pp_lazy_empty_cnt[i]);
        fprintf(f, "hist_lazy_plus_tmpl_cnt_%s\t%llu\n", ub[i], (unsigned long long)s->hist_lazy_plus_tmpl_cnt[i]);
        fprintf(f, "hist_lazy_plus_tmpl_bytes_%s\t%llu\n", ub[i], (unsigned long long)s->hist_lazy_plus_tmpl_bytes[i]);
        fprintf(f, "hist_lazy_plus_tmpl_ntok_%s\t%llu\n", ub[i], (unsigned long long)s->hist_lazy_plus_tmpl_ntok[i]);
        fprintf(f, "hist_lazy_plus_clean_%s\t%llu\n", ub[i], (unsigned long long)s->hist_lazy_plus_clean_cnt[i]);
        fprintf(f, "hist_lazy_plus_complex_%s\t%llu\n", ub[i], (unsigned long long)s->hist_lazy_plus_complex_cnt[i]);
        fprintf(f, "hist_lazy_plus_xlist_%s\t%llu\n", ub[i], (unsigned long long)s->hist_lazy_plus_xlist_cnt[i]);
    }

    fprintf(f, "tmpl_compile_total\t%llu\n", (unsigned long long)s->tmpl_compile_total);
    fprintf(f, "tmpl_compile_in_pp\t%llu\n", (unsigned long long)s->tmpl_compile_in_pp);
    fprintf(f, "tmpl_compile_batch_hit\t%llu\n", (unsigned long long)s->tmpl_compile_batch_hit);
    fprintf(f, "tmpl_compile_clean\t%llu\n", (unsigned long long)s->tmpl_compile_clean);
    fprintf(f, "tmpl_compile_complex\t%llu\n", (unsigned long long)s->tmpl_compile_complex);
    fprintf(f, "tmpl_compile_xlist_cm8\t%llu\n", (unsigned long long)s->tmpl_compile_xlist_cm8);
    fprintf(f, "tmpl_compile_oversize_cm8\t%llu\n", (unsigned long long)s->tmpl_compile_oversize_cm8);
    fprintf(f, "tmpl_recompile_calls\t%llu\n", (unsigned long long)s->tmpl_recompile_calls);
    fprintf(f, "tmpl_reval_calls\t%llu\n", (unsigned long long)s->tmpl_reval_calls);
    fprintf(f, "tmpl_reval_ok\t%llu\n", (unsigned long long)s->tmpl_reval_ok);
    fprintf(f, "tmpl_reval_fail_pdep_max\t%llu\n", (unsigned long long)s->tmpl_reval_fail_pdep_max);
    fprintf(f, "tmpl_reval_fail_ver_mismatch\t%llu\n", (unsigned long long)s->tmpl_reval_fail_ver_mismatch);
    fprintf(f, "tmpl_reval_dep_checks\t%llu\n", (unsigned long long)s->tmpl_reval_dep_checks);

    fprintf(f, "ca_calls\t%llu\n", (unsigned long long)s->ca_calls);
    fprintf(f, "ca_from_body\t%llu\n", (unsigned long long)s->ca_from_body);
    fprintf(f, "ca_from_raw\t%llu\n", (unsigned long long)s->ca_from_raw);
    fprintf(f, "ca_variadic\t%llu\n", (unsigned long long)s->ca_variadic);
    fprintf(f, "ca_arity_fail\t%llu\n", (unsigned long long)s->ca_arity_fail);
    fprintf(f, "ca_unclosed\t%llu\n", (unsigned long long)s->ca_unclosed);
    for (uint32_t i = 0u; i < 9u; i += 1u) fprintf(f, "ca_param_%u\t%llu\n", i, (unsigned long long)s->ca_param_hist[i]);
    for (uint32_t i = 0u; i < 9u; i += 1u) fprintf(f, "ca_argc_%u\t%llu\n", i, (unsigned long long)s->ca_argc_hist[i]);
    const char* sb[9] = { "0", "1", "2_4", "5_8", "9_16", "17_32", "33_63", "64_127", "128P" };
    for (uint32_t i = 0u; i < 9u; i += 1u) fprintf(f, "ca_span_%s\t%llu\n", sb[i], (unsigned long long)s->ca_span_hist[i]);
    const char* ab[8] = { "0", "1", "2", "3_4", "5_8", "9_16", "17_63", "64P" };
    for (uint32_t i = 0u; i < 8u; i += 1u) fprintf(f, "ca_arglen_%s\t%llu\n", ab[i], (unsigned long long)s->ca_arglen_hist[i]);
    fprintf(f, "ca_arg_total\t%llu\n", (unsigned long long)s->ca_arg_total);
    fprintf(f, "ca_span_toks_sum\t%llu\n", (unsigned long long)s->ca_span_toks_sum);
    fprintf(f, "ca_fast_path_taken\t%llu\n", (unsigned long long)s->ca_fast_path_taken);
    fprintf(f, "ca_scalar_path_taken\t%llu\n", (unsigned long long)s->ca_scalar_path_taken);
    fprintf(f, "ca_scalar_reason_gt64\t%llu\n", (unsigned long long)s->ca_scalar_reason_gt64);
    fprintf(f, "ca_scalar_reason_lp_only\t%llu\n", (unsigned long long)s->ca_scalar_reason_lp_only);
    fprintf(f, "ca_scalar_reason_id_only_raw\t%llu\n", (unsigned long long)s->ca_scalar_reason_id_only_raw);
    fprintf(f, "ca_scalar_reason_id_only_body\t%llu\n", (unsigned long long)s->ca_scalar_reason_id_only_body);
    fprintf(f, "ca_scalar_reason_lp_and_id\t%llu\n", (unsigned long long)s->ca_scalar_reason_lp_and_id);
    fprintf(f, "ca_fast_cb_iters\t%llu\n", (unsigned long long)s->ca_fast_cb_iters);
    fprintf(f, "ca_scalar_ev_iters\t%llu\n", (unsigned long long)s->ca_scalar_ev_iters);
    fprintf(f, "ca_scalar_ev_lp\t%llu\n", (unsigned long long)s->ca_scalar_ev_lp);
    fprintf(f, "ca_scalar_ev_rp\t%llu\n", (unsigned long long)s->ca_scalar_ev_rp);
    fprintf(f, "ca_scalar_ev_cm\t%llu\n", (unsigned long long)s->ca_scalar_ev_cm);
    fprintf(f, "ca_scalar_ev_id_mac\t%llu\n", (unsigned long long)s->ca_scalar_ev_id_mac);
    fprintf(f, "ca_scalar_ev_id_nonmac\t%llu\n", (unsigned long long)s->ca_scalar_ev_id_nonmac);
    const char* db[6] = { "dp1", "dp2", "dp3", "dp4", "dp5P", "unclosed" };
    for (uint32_t i = 0u; i < 6u; i += 1u) fprintf(f, "ca_maxdp_%s\t%llu\n", db[i], (unsigned long long)s->ca_maxdp_hist[i]);
    fprintf(f, "ca_avx_fits64_flat_nomac\t%llu\n", (unsigned long long)s->ca_avx_fits64_flat_nomac);
    fprintf(f, "ca_avx_fits64_flat_withmac\t%llu\n", (unsigned long long)s->ca_avx_fits64_flat_withmac);
    fprintf(f, "ca_avx_fits64_nested\t%llu\n", (unsigned long long)s->ca_avx_fits64_nested);
    fprintf(f, "ca_avx_gt64\t%llu\n", (unsigned long long)s->ca_avx_gt64);
    fprintf(f, "ca_avx_ev_fits64_flat_nomac\t%llu\n", (unsigned long long)s->ca_avx_ev_in_fits64_flat_nomac);
    fprintf(f, "ca_avx_ev_fits64_flat_withmac\t%llu\n", (unsigned long long)s->ca_avx_ev_in_fits64_flat_withmac);
    fprintf(f, "ca_avx_ev_fits64_nested\t%llu\n", (unsigned long long)s->ca_avx_ev_in_fits64_nested);
    fprintf(f, "ca_avx_ev_gt64\t%llu\n", (unsigned long long)s->ca_avx_ev_in_gt64);

    for (uint32_t i = 0u; i < 6u; i += 1u) fprintf(f, "exec_active_depth_%u\t%llu\n", i, (unsigned long long)s->exec_active_depth_hist[i]);

    fprintf(f, "stop_tag1_6_total\t%llu\n", (unsigned long long)s->stop_tag1_6_total);
    fprintf(f, "stop_tag7_calls\t%llu\n", (unsigned long long)s->stop_tag7_calls);
    fprintf(f, "stop_tag7_burst4_plain\t%llu\n", (unsigned long long)s->stop_tag7_burst4_plain);
    fprintf(f, "stop_tag7_burst4_tag2\t%llu\n", (unsigned long long)s->stop_tag7_burst4_tag2);
    fprintf(f, "stop_tag7_scalar_1\t%llu\n", (unsigned long long)s->stop_tag7_scalar_1);
    fprintf(f, "stop_tag7_gap_single\t%llu\n", (unsigned long long)s->stop_tag7_gap_single);
    fprintf(f, "stop_tag7_gap_empty\t%llu\n", (unsigned long long)s->stop_tag7_gap_empty);
    fprintf(f, "stop_tag7_gap_lit\t%llu\n", (unsigned long long)s->stop_tag7_gap_lit);
    fprintf(f, "stop_tag7_fallthrough\t%llu\n", (unsigned long long)s->stop_tag7_fallthrough);
    fprintf(f, "stop_tag8_calls\t%llu\n", (unsigned long long)s->stop_tag8_calls);
    fprintf(f, "stop_tag8_hit_1p\t%llu\n", (unsigned long long)s->stop_tag8_hit_1p);
    fprintf(f, "stop_tag8_hit_2p\t%llu\n", (unsigned long long)s->stop_tag8_hit_2p);
    fprintf(f, "stop_tag8_hit_gt16\t%llu\n", (unsigned long long)s->stop_tag8_hit_gt16);
    fprintf(f, "stop_tag8_hit_mac_arg\t%llu\n", (unsigned long long)s->stop_tag8_hit_mac_arg);
    fprintf(f, "stop_tag8_fallthrough\t%llu\n", (unsigned long long)s->stop_tag8_fallthrough);
    fprintf(f, "stop_tag8_out_toks\t%llu\n", (unsigned long long)s->stop_tag8_out_toks);
    fprintf(f, "stop_slow_calls\t%llu\n", (unsigned long long)s->stop_slow_calls);
    fprintf(f, "stop_slow_mid0\t%llu\n", (unsigned long long)s->stop_slow_mid0);
    fprintf(f, "stop_slow_spilled_direct\t%llu\n", (unsigned long long)s->stop_slow_spilled_direct);
    fprintf(f, "stop_slow_soa_ok\t%llu\n", (unsigned long long)s->stop_slow_soa_ok);
    fprintf(f, "stop_slow_defer_raw\t%llu\n", (unsigned long long)s->stop_slow_defer_raw);
    fprintf(f, "stop_slow_prosser\t%llu\n", (unsigned long long)s->stop_slow_prosser);
    fprintf(f, "stop_slow_prosser_defer\t%llu\n", (unsigned long long)s->stop_slow_prosser_defer);
    fprintf(f, "stop_slow_prosser_in_toks\t%llu\n", (unsigned long long)s->stop_slow_prosser_in_toks);
    fprintf(f, "stop_slow_prosser_out_toks\t%llu\n", (unsigned long long)s->stop_slow_prosser_out_toks);

    for (uint32_t d = 0u; d < 2u; d += 1u)
    {
        const char* p = d == 0u ? "top" : "nest";
        fprintf(f, "em_%s_empty\t%llu\n", p, (unsigned long long)s->em_empty[d]);
        fprintf(f, "em_%s_single\t%llu\n", p, (unsigned long long)s->em_single[d]);
        fprintf(f, "em_%s_dyn\t%llu\n", p, (unsigned long long)s->em_dyn[d]);
        fprintf(f, "em_%s_func_nocall\t%llu\n", p, (unsigned long long)s->em_func_nocall[d]);
        fprintf(f, "em_%s_func_empty\t%llu\n", p, (unsigned long long)s->em_func_empty[d]);
        fprintf(f, "em_%s_cm5_obj\t%llu\n", p, (unsigned long long)s->em_cm5_obj[d]);
        fprintf(f, "em_%s_cm5_func\t%llu\n", p, (unsigned long long)s->em_cm5_func[d]);
        fprintf(f, "em_%s_cm4_empty\t%llu\n", p, (unsigned long long)s->em_cm4_empty[d]);
        fprintf(f, "em_%s_cm7_obj\t%llu\n", p, (unsigned long long)s->em_cm7_obj[d]);
        fprintf(f, "em_%s_cm7_fast\t%llu\n", p, (unsigned long long)s->em_cm7_fast[d]);
        fprintf(f, "em_%s_cm7_slow\t%llu\n", p, (unsigned long long)s->em_cm7_slow[d]);
        fprintf(f, "em_%s_cm38_xobj\t%llu\n", p, (unsigned long long)s->em_cm38_xobj[d]);
        fprintf(f, "em_%s_cm38_xfunc1\t%llu\n", p, (unsigned long long)s->em_cm38_xfunc1[d]);
    }
    fprintf(f, "em_cm7_fast_bc_ops\t%llu\n", (unsigned long long)s->em_cm7_fast_bc_ops);
    fprintf(f, "em_cm7_fast_bc_lit\t%llu\n", (unsigned long long)s->em_cm7_fast_bc_lit);
    fprintf(f, "em_cm7_fast_bc_arg\t%llu\n", (unsigned long long)s->em_cm7_fast_bc_arg);
    fprintf(f, "em_cm7_fast_out_toks\t%llu\n", (unsigned long long)s->em_cm7_fast_out_toks);
    fprintf(f, "em_cm7_slow_out_toks\t%llu\n", (unsigned long long)s->em_cm7_slow_out_toks);
    fprintf(f, "em_cm38_xobj_out_toks\t%llu\n", (unsigned long long)s->em_cm38_xobj_out_toks);
    fprintf(f, "em_cm38_xfunc1_out_toks\t%llu\n", (unsigned long long)s->em_cm38_xfunc1_out_toks);

    fprintf(f, "fb_active_limit\t%llu\n", (unsigned long long)s->fb_active_limit);
    fprintf(f, "fb_active_id\t%llu\n", (unsigned long long)s->fb_active_id);
    fprintf(f, "fb_single_chain\t%llu\n", (unsigned long long)s->fb_single_chain);
    fprintf(f, "fb_plan_active_overlap\t%llu\n", (unsigned long long)s->fb_plan_active_overlap);
    fprintf(f, "fb_cm4_arity_or_mac\t%llu\n", (unsigned long long)s->fb_cm4_arity_or_mac);
    fprintf(f, "fb_cm7_arity\t%llu\n", (unsigned long long)s->fb_cm7_arity);
    fprintf(f, "fb_cm7_fast_fail\t%llu\n", (unsigned long long)s->fb_cm7_fast_fail);
    fprintf(f, "fb_cm7_slow_fail\t%llu\n", (unsigned long long)s->fb_cm7_slow_fail);
    fprintf(f, "fb_cm38_xobj_fail\t%llu\n", (unsigned long long)s->fb_cm38_xobj_fail);
    fprintf(f, "fb_cm38_xfunc1_fail\t%llu\n", (unsigned long long)s->fb_cm38_xfunc1_fail);
    fprintf(f, "fb_cm38_unhandled\t%llu\n", (unsigned long long)s->fb_cm38_unhandled);
    fprintf(f, "fb_other\t%llu\n", (unsigned long long)s->fb_other);

    fprintf(f, "ts_calls\t%llu\n", (unsigned long long)s->ts_calls);
    fprintf(f, "ts_obj\t%llu\n", (unsigned long long)s->ts_obj);
    fprintf(f, "ts_prescan_only\t%llu\n", (unsigned long long)s->ts_prescan_only);
    fprintf(f, "ts_has_paste\t%llu\n", (unsigned long long)s->ts_has_paste);
    fprintf(f, "ts_has_str\t%llu\n", (unsigned long long)s->ts_has_str);
    fprintf(f, "ts_has_dyn\t%llu\n", (unsigned long long)s->ts_has_dyn);
    fprintf(f, "ts_has_call_obj\t%llu\n", (unsigned long long)s->ts_has_call_obj);
    fprintf(f, "ts_has_param_call\t%llu\n", (unsigned long long)s->ts_has_param_call);
    fprintf(f, "ts_expand_range_calls\t%llu\n", (unsigned long long)s->ts_expand_range_calls);
    fprintf(f, "ts_bc_paste_calls\t%llu\n", (unsigned long long)s->ts_bc_paste_calls);
    fprintf(f, "ts_bc_str_raw\t%llu\n", (unsigned long long)s->ts_bc_str_raw);
    fprintf(f, "ts_bc_str_exp\t%llu\n", (unsigned long long)s->ts_bc_str_exp);
    fprintf(f, "ts_bc_dyn\t%llu\n", (unsigned long long)s->ts_bc_dyn);
    fprintf(f, "ts_bc_call_obj\t%llu\n", (unsigned long long)s->ts_bc_call_obj);
    fprintf(f, "ts_rollback\t%llu\n", (unsigned long long)s->ts_rollback);

    fprintf(f, "pp_paste_fast_calls\t%llu\n", (unsigned long long)s->pp_paste_fast_calls);
    fprintf(f, "pp_paste_fast_ok\t%llu\n", (unsigned long long)s->pp_paste_fast_ok);
    fprintf(f, "pp_paste_cold_calls\t%llu\n", (unsigned long long)s->pp_paste_cold_calls);
    fprintf(f, "pp_str_soa_calls\t%llu\n", (unsigned long long)s->pp_str_soa_calls);
    fprintf(f, "pp_str_cold_calls\t%llu\n", (unsigned long long)s->pp_str_cold_calls);
    fprintf(f, "pp_stream_calls\t%llu\n", (unsigned long long)s->pp_stream_calls);
    fprintf(f, "pp_stream_deep_calls\t%llu\n", (unsigned long long)s->pp_stream_deep_calls);
    fprintf(f, "lex_stream_calls\t%llu\n", (unsigned long long)s->lex_stream_calls);
    fprintf(f, "pp_hs_union_add\t%llu\n", (unsigned long long)s->pp_hs_union_add);
    fprintf(f, "pp_hs_union_two\t%llu\n", (unsigned long long)s->pp_hs_union_two);
    fprintf(f, "pp_hs_intersect_add\t%llu\n", (unsigned long long)s->pp_hs_intersect_add);
    fprintf(f, "pp_xlist_calls\t%llu\n", (unsigned long long)s->pp_xlist_calls);
    fprintf(f, "pp_xlist_fallback_range\t%llu\n", (unsigned long long)s->pp_xlist_fallback_range);
    fprintf(f, "pp_xlist_rows\t%llu\n", (unsigned long long)s->pp_xlist_rows);
    fprintf(f, "pp_xlist_rows_fast\t%llu\n", (unsigned long long)s->pp_xlist_rows_fast);
    fprintf(f, "pp_xlist_rows_slow\t%llu\n", (unsigned long long)s->pp_xlist_rows_slow);
    fprintf(f, "pp_xlist1_calls\t%llu\n", (unsigned long long)s->pp_xlist1_calls);
    fprintf(f, "pp_finish_defer_calls\t%llu\n", (unsigned long long)s->pp_finish_defer_calls);
    fprintf(f, "pp_spill_run_calls\t%llu\n", (unsigned long long)s->pp_spill_run_calls);
    fprintf(f, "pp_spill_run_toks\t%llu\n", (unsigned long long)s->pp_spill_run_toks);
    fprintf(f, "pp_emit_spill_calls\t%llu\n", (unsigned long long)s->pp_emit_spill_calls);

    fprintf(f, "mem_max_macro_count\t%llu\n", (unsigned long long)s->mem_max_macro_count);
    fprintf(f, "mem_max_ident_count\t%llu\n", (unsigned long long)s->mem_max_ident_count);
    fprintf(f, "mem_max_pp_tok_used\t%llu\n", (unsigned long long)s->mem_max_pp_tok_used);
    fprintf(f, "mem_max_pp_tmpl_used\t%llu\n", (unsigned long long)s->mem_max_pp_tmpl_used);
    fprintf(f, "mem_max_pp_bc_used\t%llu\n", (unsigned long long)s->mem_max_pp_bc_used);
    fprintf(f, "mem_max_pp_pdep_used\t%llu\n", (unsigned long long)s->mem_max_pp_pdep_used);
    fprintf(f, "mem_max_pp_hs_used\t%llu\n", (unsigned long long)s->mem_max_pp_hs_used);
    fprintf(f, "mem_max_pp_spill_tail\t%llu\n", (unsigned long long)s->mem_max_pp_spill_tail);
    fprintf(f, "mem_sum_distinct_mids_pp\t%llu\n", (unsigned long long)s->mem_sum_distinct_mids_pp);
    fprintf(f, "mem_max_distinct_mids_pp\t%llu\n", (unsigned long long)s->mem_max_distinct_mids_pp);
    fprintf(f, "mem_max_mid_span_pp\t%llu\n", (unsigned long long)s->mem_max_mid_span_pp);
    fclose(f);
}

#endif
