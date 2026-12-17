// Disposable Sub-Census 4D (#5274) read-only cold-call escape reason census header.
// Zero production changes; produces 100% byte-identical .o outputs.
#ifndef BUSTER_WF_PROBE_4D_H
#define BUSTER_WF_PROBE_4D_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

enum Wf4dReasonBits
{
    WF4D_BIT_ST_LE16_GP     = 1u << 0,  // <=16B GP1/GP2 by-value struct arg
    WF4D_BIT_ST_GT16_X87    = 1u << 1,  // >16B struct / x87 / ldouble / __int128 arg
    WF4D_BIT_SSE_ARG        = 1u << 2,  // scalar float/double arg
    WF4D_BIT_SSE_RET        = 1u << 3,  // scalar float/double return
    WF4D_BIT_BOOL           = 1u << 4,  // _Bool param/arg/return
    WF4D_BIT_GT6_GP         = 1u << 5,  // >6 GP register slots (GP/small-struct stack overflow)
    WF4D_BIT_VARIADIC       = 1u << 6,  // variadic signature
    WF4D_BIT_INDIRECT       = 1u << 7,  // indirect function-pointer call
    WF4D_BIT_SRET_GT16      = 1u << 8,  // >16B sret / x87 / ldouble / __int128 return
    WF4D_BIT_NONLEAF_ARG    = 1u << 9,  // non-leaf / complex arg expression
    WF4D_BIT_NO_SIG         = 1u << 10, // direct call with sig == NULL (undeclared / K&R)
    WF4D_BIT_LBASE_OVF      = 1u << 11, // lbase + 6 > 128 nesting overflow
    WF4D_BIT_BUILTIN        = 1u << 12, // __builtin_* handled in full_cold
    WF4D_BIT_ST_RET_LE16    = 1u << 13, // info: <=16B GP struct return
    WF4D_NUM_BITS           = 14u
};

static const char* const g_wf4d_bit_names[WF4D_NUM_BITS] = {
    "ST_LE16_GP",
    "ST_GT16_X87_I128",
    "SSE_ARG",
    "SSE_RET",
    "BOOL",
    "GT6_GP",
    "VARIADIC",
    "INDIRECT",
    "SRET_GT16_X87_I128",
    "NONLEAF_ARG",
    "NO_SIG_UNDECL",
    "LBASE_OVF",
    "BUILTIN",
    "ST_RET_LE16",
};

#define WF4D_COMBO_CAP (1u << WF4D_NUM_BITS)
static uint64_t g_wf4d_combo[WF4D_COMBO_CAP];
static uint64_t g_wf4d_combo_slow_scan[WF4D_COMBO_CAP];

static uint64_t g_wf4d_direct_hot_total = 0u;
static uint64_t g_wf4d_direct_hot_fast = 0u;
static uint64_t g_wf4d_direct_hot_multi = 0u;
static uint64_t g_wf4d_slow_cold_entered = 0u;
static uint64_t g_wf4d_slow_lane1_var_leaf = 0u;
static uint64_t g_wf4d_slow_lane2_st_fp_leaf = 0u;
static uint64_t g_wf4d_slow_lane2_has_st_arg = 0u;
static uint64_t g_wf4d_slow_lane2_has_sse_arg = 0u;
static uint64_t g_wf4d_slow_lane2_has_st_ret = 0u;
static uint64_t g_wf4d_slow_lane2_has_sse_ret = 0u;

static uint64_t g_wf4d_full_cold_total = 0u;
static uint64_t g_wf4d_full_entry_src[3]; // 0=slow_direct, 1=slow_indirect, 2=postfix_indirect
static uint64_t g_wf4d_scan_slow_calls = 0u;
static uint64_t g_wf4d_scan_slow_nargs = 0u;
static uint64_t g_wf4d_scan_slow_words = 0u;
static uint64_t g_wf4d_full_nargs_hist[10]; // 0,1,2,3,4,5,6,7,8,>=9
static uint64_t g_wf4d_full_nonleaf_cnt_hist[5]; // 0,1,2,3,>=4
static uint64_t g_wf4d_full_gp1_struct_args = 0u;
static uint64_t g_wf4d_full_gp2_struct_args = 0u;
static uint64_t g_wf4d_full_sse_args_total = 0u;
static uint64_t g_wf4d_full_stack_bytes_nonzero = 0u;
static uint64_t g_wf4d_full_proto_materialized = 0u;
static uint64_t g_wf4d_full_small_int_param = 0u; // <32-bit param (char/short) disqualifying pty_plain_gp

static uint32_t g_wf4d_cur_entry_src = 0u;
static uint32_t g_wf4d_cur_lbase_ovf = 0u;
static uint32_t g_wf4d_cur_used_slow_scan = 0u;

static void wf4d_fmt_mask(uint32_t mask, char* buf, size_t cap)
{
    if (mask == 0u)
    {
        snprintf(buf, cap, "NONE_OTHER");
    }
    else
    {
        size_t pos = 0u;
        buf[0] = '\0';
        for (uint32_t b = 0u; b < WF4D_NUM_BITS; b += 1u)
        {
            if (((mask >> b) & 1u) != 0u)
            {
                const int w = snprintf(buf + pos, cap - pos, "%s%s", pos > 0u ? "+" : "", g_wf4d_bit_names[b]);
                if (w > 0 && pos + (size_t)w < cap) pos += (size_t)w;
            }
        }
    }
}

static void wf4d_dump_report(void)
{
    const char* const out_path = getenv("BUSTER_4D_OUT");
    FILE* f = stderr;
    bool close_f = false;
    if (out_path != NULL && out_path[0] != '\0')
    {
        FILE* const fp = fopen(out_path, "w");
        if (fp != NULL) { f = fp; close_f = true; }
    }
    fprintf(f, "# CALL_OVERVIEW\n");
    fprintf(f, "direct_hot_total\t%llu\n", (unsigned long long)g_wf4d_direct_hot_total);
    fprintf(f, "direct_hot_fast\t%llu\n", (unsigned long long)g_wf4d_direct_hot_fast);
    fprintf(f, "direct_hot_multi\t%llu\n", (unsigned long long)g_wf4d_direct_hot_multi);
    fprintf(f, "slow_cold_entered\t%llu\n", (unsigned long long)g_wf4d_slow_cold_entered);
    fprintf(f, "slow_lane1_var_leaf\t%llu\n", (unsigned long long)g_wf4d_slow_lane1_var_leaf);
    fprintf(f, "slow_lane2_st_fp_leaf\t%llu\n", (unsigned long long)g_wf4d_slow_lane2_st_fp_leaf);
    fprintf(f, "slow_lane2_has_st_arg\t%llu\n", (unsigned long long)g_wf4d_slow_lane2_has_st_arg);
    fprintf(f, "slow_lane2_has_sse_arg\t%llu\n", (unsigned long long)g_wf4d_slow_lane2_has_sse_arg);
    fprintf(f, "slow_lane2_has_st_ret\t%llu\n", (unsigned long long)g_wf4d_slow_lane2_has_st_ret);
    fprintf(f, "slow_lane2_has_sse_ret\t%llu\n", (unsigned long long)g_wf4d_slow_lane2_has_sse_ret);
    fprintf(f, "full_cold_total\t%llu\n", (unsigned long long)g_wf4d_full_cold_total);
    fprintf(f, "full_entry_slow_direct\t%llu\n", (unsigned long long)g_wf4d_full_entry_src[0]);
    fprintf(f, "full_entry_slow_indirect\t%llu\n", (unsigned long long)g_wf4d_full_entry_src[1]);
    fprintf(f, "full_entry_postfix_indirect\t%llu\n", (unsigned long long)g_wf4d_full_entry_src[2]);
    fprintf(f, "scan_args_slow_calls\t%llu\n", (unsigned long long)g_wf4d_scan_slow_calls);
    fprintf(f, "scan_args_slow_nargs\t%llu\n", (unsigned long long)g_wf4d_scan_slow_nargs);
    fprintf(f, "scan_args_slow_words\t%llu\n", (unsigned long long)g_wf4d_scan_slow_words);
    fprintf(f, "full_gp1_struct_args\t%llu\n", (unsigned long long)g_wf4d_full_gp1_struct_args);
    fprintf(f, "full_gp2_struct_args\t%llu\n", (unsigned long long)g_wf4d_full_gp2_struct_args);
    fprintf(f, "full_sse_args_total\t%llu\n", (unsigned long long)g_wf4d_full_sse_args_total);
    fprintf(f, "full_stack_bytes_nonzero\t%llu\n", (unsigned long long)g_wf4d_full_stack_bytes_nonzero);
    fprintf(f, "full_proto_materialized\t%llu\n", (unsigned long long)g_wf4d_full_proto_materialized);
    fprintf(f, "full_small_int_param\t%llu\n", (unsigned long long)g_wf4d_full_small_int_param);

    fprintf(f, "# NARGS_HIST\n");
    for (uint32_t i = 0u; i < 10u; i += 1u)
    {
        fprintf(f, "nargs_%s%u\t%llu\n", i == 9u ? "ge" : "", i, (unsigned long long)g_wf4d_full_nargs_hist[i]);
    }
    fprintf(f, "# NONLEAF_CNT_HIST\n");
    for (uint32_t i = 0u; i < 5u; i += 1u)
    {
        fprintf(f, "nonleaf_%s%u\t%llu\n", i == 4u ? "ge" : "", i, (unsigned long long)g_wf4d_full_nonleaf_cnt_hist[i]);
    }

    // Marginal per-bit counts (a call with multiple reasons appears in each of its reason bits)
    uint64_t marg[WF4D_NUM_BITS];
    uint64_t marg_ss[WF4D_NUM_BITS];
    memset(marg, 0, sizeof(marg));
    memset(marg_ss, 0, sizeof(marg_ss));
    for (uint32_t m = 0u; m < WF4D_COMBO_CAP; m += 1u)
    {
        const uint64_t c = g_wf4d_combo[m];
        if (c == 0u) continue;
        const uint64_t ss = g_wf4d_combo_slow_scan[m];
        for (uint32_t b = 0u; b < WF4D_NUM_BITS; b += 1u)
        {
            if (((m >> b) & 1u) != 0u)
            {
                marg[b] += c;
                marg_ss[b] += ss;
            }
        }
    }
    fprintf(f, "# MARGINAL_REASONS\n");
    fprintf(f, "reason\tcalls\tpct_full\tslow_scan_calls\n");
    for (uint32_t b = 0u; b < WF4D_NUM_BITS; b += 1u)
    {
        fprintf(f, "%s\t%llu\t%.2f\t%llu\n",
                g_wf4d_bit_names[b],
                (unsigned long long)marg[b],
                g_wf4d_full_cold_total > 0u ? (100.0 * (double)marg[b] / (double)g_wf4d_full_cold_total) : 0.0,
                (unsigned long long)marg_ss[b]);
    }

    // Coverage buckets for candidate warm fast-call lanes (direct calls, excl. indirect/variadic/builtin/sret/>16B/x87/>6GP/no-sig/lbase):
    const uint32_t hard_excl = WF4D_BIT_ST_GT16_X87 | WF4D_BIT_GT6_GP | WF4D_BIT_VARIADIC |
                               WF4D_BIT_INDIRECT | WF4D_BIT_SRET_GT16 | WF4D_BIT_NO_SIG |
                               WF4D_BIT_LBASE_OVF | WF4D_BIT_BUILTIN;
    uint64_t cov_gp_struct_only = 0u;          // direct, <=6 GP, GP1/GP2 struct args (incl nonleaf)
    uint64_t cov_gp_struct_plus_sse = 0u;      // + SSE args/ret
    uint64_t cov_gp_struct_plus_sse_bool = 0u; // + _Bool
    uint64_t cov_indirect_all = 0u;
    uint64_t cov_variadic_all = 0u;
    for (uint32_t m = 0u; m < WF4D_COMBO_CAP; m += 1u)
    {
        const uint64_t c = g_wf4d_combo[m];
        if (c == 0u) continue;
        if ((m & WF4D_BIT_INDIRECT) != 0u) cov_indirect_all += c;
        if ((m & WF4D_BIT_VARIADIC) != 0u) cov_variadic_all += c;
        if ((m & hard_excl) == 0u)
        {
            const bool has_sse = (m & (WF4D_BIT_SSE_ARG | WF4D_BIT_SSE_RET)) != 0u;
            const bool has_bool = (m & WF4D_BIT_BOOL) != 0u;
            if (!has_sse && !has_bool) cov_gp_struct_only += c;
            if (!has_bool) cov_gp_struct_plus_sse += c;
            cov_gp_struct_plus_sse_bool += c;
        }
    }
    fprintf(f, "# LANE_COVERAGE\n");
    fprintf(f, "cov_direct_gp_struct_only\t%llu\n", (unsigned long long)cov_gp_struct_only);
    fprintf(f, "cov_direct_gp_struct_plus_sse\t%llu\n", (unsigned long long)cov_gp_struct_plus_sse);
    fprintf(f, "cov_direct_gp_struct_plus_sse_bool\t%llu\n", (unsigned long long)cov_gp_struct_plus_sse_bool);
    fprintf(f, "cov_indirect_all\t%llu\n", (unsigned long long)cov_indirect_all);
    fprintf(f, "cov_variadic_all\t%llu\n", (unsigned long long)cov_variadic_all);

    fprintf(f, "# EXACT_COMBINATIONS\n");
    fprintf(f, "mask_hex\tcalls\tpct_full\tslow_scan_calls\tcombo_name\n");
    char nbuf[256];
    for (uint32_t m = 0u; m < WF4D_COMBO_CAP; m += 1u)
    {
        const uint64_t c = g_wf4d_combo[m];
        if (c != 0u)
        {
            wf4d_fmt_mask(m, nbuf, sizeof(nbuf));
            fprintf(f, "0x%04x\t%llu\t%.2f\t%llu\t%s\n",
                    m,
                    (unsigned long long)c,
                    g_wf4d_full_cold_total > 0u ? (100.0 * (double)c / (double)g_wf4d_full_cold_total) : 0.0,
                    (unsigned long long)g_wf4d_combo_slow_scan[m],
                    nbuf);
        }
    }
    fflush(f);
    if (close_f) fclose(f);
}

#endif
