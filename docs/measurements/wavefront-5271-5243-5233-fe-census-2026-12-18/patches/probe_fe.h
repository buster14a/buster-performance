#ifndef BUSTER_WF_PROBE_FE_H
#define BUSTER_WF_PROBE_FE_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef struct WfFeProbeStats WfFeProbeStats;
struct WfFeProbeStats
{
    // Part A (#5271): wf_handle_directive & #define bursts
    uint64_t dir_calls;
    uint64_t dir_iters;
    uint64_t dir_kind[6]; // 0=endif, 1=else/elif, 2=ifdef/ifndef, 3=if, 4=undef, 5=slow_other
    uint64_t def_stop_lex;
    uint64_t def_total;
    uint64_t def_path[6]; // 0=empty_fast, 1=int_le64, 2=full_le64, 3=int_gt64, 4=full_gt64, 5=slow
    uint64_t def_name_tier[4]; // 0=1..8B, 1=9..24B, 2=25..56B, 3=>56B
    uint64_t def_new_macro;
    uint64_t def_redef_macro;
    uint64_t def_new_ident;
    uint64_t def_exist_ident;

    // #define burst histograms: buckets 0:(len==1), 1:(2..3), 2:(4..7), 3:(8..15), 4:(>=16)
    uint64_t def_inloop_runs[5];
    uint64_t def_inloop_defs[5];
    uint64_t def_inloop_max;
    uint64_t def_logical_runs[5];
    uint64_t def_logical_defs[5];
    uint64_t def_logical_max;
    uint64_t def_comment_gap_continues;
    uint64_t anydir_inloop_runs[5];
    uint64_t anydir_inloop_dirs[5];
    uint64_t anydir_inloop_max;

    // Runtime state for #define runs
    uint32_t cur_inloop_def_run;
    uint32_t cur_inloop_any_run;
    uint32_t cur_logical_def_run;
    bool cur_logical_active;
    bool cur_logical_left_loop;
    const uint8_t* last_def_src;
    uint32_t last_def_tile_count;

    // Part B (#5243): wf_intern_batch_t1s_4w
    uint64_t t1s_calls;
    uint64_t t1s_total_idents;
    uint64_t t1s_total_misses;
    uint64_t t1s_cnt_calls[4];  // 0:(<4), 1:(4..7), 2:(8..15), 3:(>=16)
    uint64_t t1s_cnt_idents[4];
    uint64_t t1s_cnt_max;
    uint64_t t1s_rem4_idents;
    uint64_t t1s_rem8_idents;
    uint64_t t1s_m4_full_groups;
    uint64_t t1s_m4_hist[5];    // popcnt 0..4 for full 4-wide groups
    uint64_t t1s_m4_tail_groups;
    uint64_t t1s_m4_tail_hist[5];
    uint64_t t1s_m8_full_groups;
    uint64_t t1s_m8_hist[9];    // popcnt 0..8 for full 8-wide groups
    uint64_t t1s_m8_tail_groups;
    uint64_t t1s_m8_tail_hist[9];

    // Part C1 (#5233A): T1L (>24 B) & L2 probe chains post-#5369
    uint64_t t1l_batch_calls;
    uint64_t t1l_batch_lookups;
    uint64_t t1l_batch_le56;
    uint64_t t1l_batch_gt56;
    uint64_t t1l_batch_hits;
    uint64_t t1l_batch_misses;
    uint64_t t1l_batch_misses_le56;
    uint64_t t1l_batch_samegen_coll;
    uint64_t t1l_batch_samebatch_dup;
    uint64_t t1l_pp_calls;
    uint64_t t1l_pp_hits;
    uint64_t t1l_pp_misses;
    uint32_t l2_caller_tag; // 0=other/define, 1=t1l_batch, 2=t1l_pp
    uint64_t l2_calls_all;
    uint64_t l2_probe_all[4];   // probe_len 1, 2, 3, >=4
    uint64_t l2_probe_sum_all;
    uint64_t l2_probe_max_all;
    uint64_t l2_calls_t1l;
    uint64_t l2_probe_t1l[4];   // probe_len 1, 2, 3, >=4
    uint64_t l2_probe_sum_t1l;
    uint64_t l2_probe_max_t1l;
    uint64_t l2_found_t1l;
    uint64_t l2_inserted_t1l;
    uint64_t l2_calls_t1l_pp;
    uint64_t l2_probe_t1l_pp[4];

    // Part C2 (#5233B): wf_intern_chunk64 & integer batching
    uint64_t c64_chunks_total;
    uint64_t c64_dec_blk_taken;
    uint64_t c64_dec_blk_ints;
    uint64_t c64_chunks_any_int;
    uint64_t c64_chunks_i1;
    uint64_t c64_chunks_r1;
    uint64_t c64_chunks_i2;
    uint64_t c64_chunks_i3;
    uint64_t c64_chunks_i4;
    uint64_t c64_tok_int1;
    uint64_t c64_tok_int2;
    uint64_t c64_tok_int3;
    uint64_t c64_tok_int4p;
    uint64_t c64_id8_gt32;
    uint64_t c64_id24_gt32;
    uint64_t ints_batch_calls;
    uint64_t ints_hex16_toks;
    uint64_t ints_slow_ext_calls;

    // Part C3 (#5233C): wf_intern_mark_batch_macros_cold
    uint64_t mm_calls;
    uint64_t mm_calls_zero_marked;
    uint64_t mm_calls_no_unit_defines;
    uint64_t mm_toks_scanned;
    uint64_t mm_chunks64;
    uint64_t mm_chunks_with_id;
    uint64_t mm_id_toks_checked;
    uint64_t mm_chunks_hit;
    uint64_t mm_toks_marked;
    uint64_t mm_marked_obj;
    uint64_t mm_marked_func_lparen;
    uint64_t mm_marked_func_nolparen;
    uint64_t mm_pp_expanded_top;
    uint64_t mm_pp_expanded_tag7;
    uint64_t mm_pp_not_expanded_func;
    uint64_t mm_pp_not_expanded_other;
};

static WfFeProbeStats wf_fe_probe;

static inline uint32_t wf_fe_run_bucket(uint32_t len)
{
    uint32_t b = 4u;
    if (len <= 1u) { b = 0u; }
    else if (len <= 3u) { b = 1u; }
    else if (len <= 7u) { b = 2u; }
    else if (len <= 15u) { b = 3u; }
    return b;
}

static inline void wf_fe_flush_inloop_def(void)
{
    const uint32_t r = wf_fe_probe.cur_inloop_def_run;
    if (r != 0u)
    {
        const uint32_t b = wf_fe_run_bucket(r);
        wf_fe_probe.def_inloop_runs[b] += 1u;
        wf_fe_probe.def_inloop_defs[b] += r;
        if (r > wf_fe_probe.def_inloop_max) { wf_fe_probe.def_inloop_max = r; }
        wf_fe_probe.cur_inloop_def_run = 0u;
    }
}

static inline void wf_fe_flush_inloop_any(void)
{
    const uint32_t r = wf_fe_probe.cur_inloop_any_run;
    if (r != 0u)
    {
        const uint32_t b = wf_fe_run_bucket(r);
        wf_fe_probe.anydir_inloop_runs[b] += 1u;
        wf_fe_probe.anydir_inloop_dirs[b] += r;
        if (r > wf_fe_probe.anydir_inloop_max) { wf_fe_probe.anydir_inloop_max = r; }
        wf_fe_probe.cur_inloop_any_run = 0u;
    }
}

static inline void wf_fe_flush_logical_def(void)
{
    const uint32_t r = wf_fe_probe.cur_logical_def_run;
    if (r != 0u)
    {
        const uint32_t b = wf_fe_run_bucket(r);
        wf_fe_probe.def_logical_runs[b] += 1u;
        wf_fe_probe.def_logical_defs[b] += r;
        if (r > wf_fe_probe.def_logical_max) { wf_fe_probe.def_logical_max = r; }
        wf_fe_probe.cur_logical_def_run = 0u;
    }
    wf_fe_probe.cur_logical_active = false;
    wf_fe_probe.cur_logical_left_loop = false;
}

static inline void wf_fe_note_dir_enter(void)
{
    wf_fe_probe.dir_calls += 1u;
    wf_fe_probe.cur_inloop_def_run = 0u;
    wf_fe_probe.cur_inloop_any_run = 0u;
}

static inline void wf_fe_note_dir_iter(void)
{
    wf_fe_probe.dir_iters += 1u;
    wf_fe_probe.cur_inloop_any_run += 1u;
}

static inline void wf_fe_note_dir_other(uint32_t kind)
{
    wf_fe_probe.dir_kind[kind] += 1u;
    wf_fe_flush_inloop_def();
    wf_fe_flush_logical_def();
}

static inline void wf_fe_note_def_stop_lex(void)
{
    wf_fe_probe.def_stop_lex += 1u;
    wf_fe_flush_inloop_def();
    wf_fe_flush_logical_def();
}

static inline void wf_fe_note_def_exec(const uint8_t* src, uint32_t tile_count, uint32_t path)
{
    wf_fe_probe.def_total += 1u;
    wf_fe_probe.def_path[path] += 1u;
    wf_fe_probe.cur_inloop_def_run += 1u;
    if (wf_fe_probe.cur_logical_active && wf_fe_probe.last_def_src == src &&
        wf_fe_probe.last_def_tile_count == tile_count)
    {
        wf_fe_probe.cur_logical_def_run += 1u;
        if (wf_fe_probe.cur_logical_left_loop)
        {
            wf_fe_probe.def_comment_gap_continues += 1u;
            wf_fe_probe.cur_logical_left_loop = false;
        }
    }
    else
    {
        wf_fe_flush_logical_def();
        wf_fe_probe.cur_logical_def_run = 1u;
        wf_fe_probe.cur_logical_active = true;
        wf_fe_probe.cur_logical_left_loop = false;
    }
    wf_fe_probe.last_def_src = src;
    wf_fe_probe.last_def_tile_count = tile_count;
}

static inline void wf_fe_note_dir_exit(void)
{
    wf_fe_flush_inloop_def();
    wf_fe_flush_inloop_any();
    if (wf_fe_probe.cur_logical_active)
    {
        wf_fe_probe.cur_logical_left_loop = true;
    }
}

static inline void wf_fe_note_def_reg(uint32_t name_len, bool is_new_mac, bool is_new_id)
{
    uint32_t t = 3u;
    if (name_len <= 8u) { t = 0u; }
    else if (name_len <= 24u) { t = 1u; }
    else if (name_len <= 56u) { t = 2u; }
    wf_fe_probe.def_name_tier[t] += 1u;
    if (is_new_mac) { wf_fe_probe.def_new_macro += 1u; }
    else { wf_fe_probe.def_redef_macro += 1u; }
    if (is_new_id) { wf_fe_probe.def_new_ident += 1u; }
    else { wf_fe_probe.def_exist_ident += 1u; }
}

static inline void wf_fe_note_l2_probe(uint32_t probe_len, bool found)
{
    const uint32_t b = (probe_len <= 1u) ? 0u : (probe_len == 2u ? 1u : (probe_len == 3u ? 2u : 3u));
    wf_fe_probe.l2_calls_all += 1u;
    wf_fe_probe.l2_probe_all[b] += 1u;
    wf_fe_probe.l2_probe_sum_all += probe_len;
    if (probe_len > wf_fe_probe.l2_probe_max_all) { wf_fe_probe.l2_probe_max_all = probe_len; }
    if (wf_fe_probe.l2_caller_tag == 1u)
    {
        wf_fe_probe.l2_calls_t1l += 1u;
        wf_fe_probe.l2_probe_t1l[b] += 1u;
        wf_fe_probe.l2_probe_sum_t1l += probe_len;
        if (probe_len > wf_fe_probe.l2_probe_max_t1l) { wf_fe_probe.l2_probe_max_t1l = probe_len; }
        if (found) { wf_fe_probe.l2_found_t1l += 1u; }
        else { wf_fe_probe.l2_inserted_t1l += 1u; }
    }
    else if (wf_fe_probe.l2_caller_tag == 2u)
    {
        wf_fe_probe.l2_calls_t1l_pp += 1u;
        wf_fe_probe.l2_probe_t1l_pp[b] += 1u;
    }
}

static void wf_fe_probe_dump(FILE* fp)
{
    wf_fe_flush_inloop_def();
    wf_fe_flush_inloop_any();
    wf_fe_flush_logical_def();
    const WfFeProbeStats* const s = &wf_fe_probe;
    fprintf(fp, "=== WF_FE_PROBE_BEGIN ===\n");
    fprintf(fp, "dir_calls=%llu\n", (unsigned long long)s->dir_calls);
    fprintf(fp, "dir_iters=%llu\n", (unsigned long long)s->dir_iters);
    fprintf(fp, "dir_kind_endif=%llu\n", (unsigned long long)s->dir_kind[0]);
    fprintf(fp, "dir_kind_else_elif=%llu\n", (unsigned long long)s->dir_kind[1]);
    fprintf(fp, "dir_kind_ifdef_ifndef=%llu\n", (unsigned long long)s->dir_kind[2]);
    fprintf(fp, "dir_kind_if=%llu\n", (unsigned long long)s->dir_kind[3]);
    fprintf(fp, "dir_kind_undef=%llu\n", (unsigned long long)s->dir_kind[4]);
    fprintf(fp, "dir_kind_slow=%llu\n", (unsigned long long)s->dir_kind[5]);
    fprintf(fp, "def_stop_lex=%llu\n", (unsigned long long)s->def_stop_lex);
    fprintf(fp, "def_total=%llu\n", (unsigned long long)s->def_total);
    fprintf(fp, "def_path_empty_fast=%llu\n", (unsigned long long)s->def_path[0]);
    fprintf(fp, "def_path_int_le64=%llu\n", (unsigned long long)s->def_path[1]);
    fprintf(fp, "def_path_full_le64=%llu\n", (unsigned long long)s->def_path[2]);
    fprintf(fp, "def_path_int_gt64=%llu\n", (unsigned long long)s->def_path[3]);
    fprintf(fp, "def_path_full_gt64=%llu\n", (unsigned long long)s->def_path[4]);
    fprintf(fp, "def_path_slow=%llu\n", (unsigned long long)s->def_path[5]);
    fprintf(fp, "def_name_t1s=%llu\n", (unsigned long long)s->def_name_tier[0]);
    fprintf(fp, "def_name_t1m=%llu\n", (unsigned long long)s->def_name_tier[1]);
    fprintf(fp, "def_name_t1l=%llu\n", (unsigned long long)s->def_name_tier[2]);
    fprintf(fp, "def_name_gt56=%llu\n", (unsigned long long)s->def_name_tier[3]);
    fprintf(fp, "def_new_macro=%llu\n", (unsigned long long)s->def_new_macro);
    fprintf(fp, "def_redef_macro=%llu\n", (unsigned long long)s->def_redef_macro);
    fprintf(fp, "def_new_ident=%llu\n", (unsigned long long)s->def_new_ident);
    fprintf(fp, "def_exist_ident=%llu\n", (unsigned long long)s->def_exist_ident);
    fprintf(fp, "def_inloop_runs=%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->def_inloop_runs[0], (unsigned long long)s->def_inloop_runs[1],
            (unsigned long long)s->def_inloop_runs[2], (unsigned long long)s->def_inloop_runs[3],
            (unsigned long long)s->def_inloop_runs[4]);
    fprintf(fp, "def_inloop_defs=%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->def_inloop_defs[0], (unsigned long long)s->def_inloop_defs[1],
            (unsigned long long)s->def_inloop_defs[2], (unsigned long long)s->def_inloop_defs[3],
            (unsigned long long)s->def_inloop_defs[4]);
    fprintf(fp, "def_inloop_max=%llu\n", (unsigned long long)s->def_inloop_max);
    fprintf(fp, "def_logical_runs=%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->def_logical_runs[0], (unsigned long long)s->def_logical_runs[1],
            (unsigned long long)s->def_logical_runs[2], (unsigned long long)s->def_logical_runs[3],
            (unsigned long long)s->def_logical_runs[4]);
    fprintf(fp, "def_logical_defs=%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->def_logical_defs[0], (unsigned long long)s->def_logical_defs[1],
            (unsigned long long)s->def_logical_defs[2], (unsigned long long)s->def_logical_defs[3],
            (unsigned long long)s->def_logical_defs[4]);
    fprintf(fp, "def_logical_max=%llu\n", (unsigned long long)s->def_logical_max);
    fprintf(fp, "def_comment_gap_continues=%llu\n", (unsigned long long)s->def_comment_gap_continues);
    fprintf(fp, "anydir_inloop_runs=%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->anydir_inloop_runs[0], (unsigned long long)s->anydir_inloop_runs[1],
            (unsigned long long)s->anydir_inloop_runs[2], (unsigned long long)s->anydir_inloop_runs[3],
            (unsigned long long)s->anydir_inloop_runs[4]);
    fprintf(fp, "anydir_inloop_dirs=%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->anydir_inloop_dirs[0], (unsigned long long)s->anydir_inloop_dirs[1],
            (unsigned long long)s->anydir_inloop_dirs[2], (unsigned long long)s->anydir_inloop_dirs[3],
            (unsigned long long)s->anydir_inloop_dirs[4]);
    fprintf(fp, "anydir_inloop_max=%llu\n", (unsigned long long)s->anydir_inloop_max);

    fprintf(fp, "t1s_calls=%llu\n", (unsigned long long)s->t1s_calls);
    fprintf(fp, "t1s_total_idents=%llu\n", (unsigned long long)s->t1s_total_idents);
    fprintf(fp, "t1s_total_misses=%llu\n", (unsigned long long)s->t1s_total_misses);
    fprintf(fp, "t1s_cnt_calls=%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->t1s_cnt_calls[0], (unsigned long long)s->t1s_cnt_calls[1],
            (unsigned long long)s->t1s_cnt_calls[2], (unsigned long long)s->t1s_cnt_calls[3]);
    fprintf(fp, "t1s_cnt_idents=%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->t1s_cnt_idents[0], (unsigned long long)s->t1s_cnt_idents[1],
            (unsigned long long)s->t1s_cnt_idents[2], (unsigned long long)s->t1s_cnt_idents[3]);
    fprintf(fp, "t1s_cnt_max=%llu\n", (unsigned long long)s->t1s_cnt_max);
    fprintf(fp, "t1s_rem4_idents=%llu\n", (unsigned long long)s->t1s_rem4_idents);
    fprintf(fp, "t1s_rem8_idents=%llu\n", (unsigned long long)s->t1s_rem8_idents);
    fprintf(fp, "t1s_m4_full_groups=%llu\n", (unsigned long long)s->t1s_m4_full_groups);
    fprintf(fp, "t1s_m4_hist=%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->t1s_m4_hist[0], (unsigned long long)s->t1s_m4_hist[1],
            (unsigned long long)s->t1s_m4_hist[2], (unsigned long long)s->t1s_m4_hist[3],
            (unsigned long long)s->t1s_m4_hist[4]);
    fprintf(fp, "t1s_m4_tail_groups=%llu\n", (unsigned long long)s->t1s_m4_tail_groups);
    fprintf(fp, "t1s_m4_tail_hist=%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->t1s_m4_tail_hist[0], (unsigned long long)s->t1s_m4_tail_hist[1],
            (unsigned long long)s->t1s_m4_tail_hist[2], (unsigned long long)s->t1s_m4_tail_hist[3],
            (unsigned long long)s->t1s_m4_tail_hist[4]);
    fprintf(fp, "t1s_m8_full_groups=%llu\n", (unsigned long long)s->t1s_m8_full_groups);
    fprintf(fp, "t1s_m8_hist=%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->t1s_m8_hist[0], (unsigned long long)s->t1s_m8_hist[1],
            (unsigned long long)s->t1s_m8_hist[2], (unsigned long long)s->t1s_m8_hist[3],
            (unsigned long long)s->t1s_m8_hist[4], (unsigned long long)s->t1s_m8_hist[5],
            (unsigned long long)s->t1s_m8_hist[6], (unsigned long long)s->t1s_m8_hist[7],
            (unsigned long long)s->t1s_m8_hist[8]);
    fprintf(fp, "t1s_m8_tail_groups=%llu\n", (unsigned long long)s->t1s_m8_tail_groups);
    fprintf(fp, "t1s_m8_tail_hist=%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->t1s_m8_tail_hist[0], (unsigned long long)s->t1s_m8_tail_hist[1],
            (unsigned long long)s->t1s_m8_tail_hist[2], (unsigned long long)s->t1s_m8_tail_hist[3],
            (unsigned long long)s->t1s_m8_tail_hist[4], (unsigned long long)s->t1s_m8_tail_hist[5],
            (unsigned long long)s->t1s_m8_tail_hist[6], (unsigned long long)s->t1s_m8_tail_hist[7],
            (unsigned long long)s->t1s_m8_tail_hist[8]);

    fprintf(fp, "t1l_batch_calls=%llu\n", (unsigned long long)s->t1l_batch_calls);
    fprintf(fp, "t1l_batch_lookups=%llu\n", (unsigned long long)s->t1l_batch_lookups);
    fprintf(fp, "t1l_batch_le56=%llu\n", (unsigned long long)s->t1l_batch_le56);
    fprintf(fp, "t1l_batch_gt56=%llu\n", (unsigned long long)s->t1l_batch_gt56);
    fprintf(fp, "t1l_batch_hits=%llu\n", (unsigned long long)s->t1l_batch_hits);
    fprintf(fp, "t1l_batch_misses=%llu\n", (unsigned long long)s->t1l_batch_misses);
    fprintf(fp, "t1l_batch_misses_le56=%llu\n", (unsigned long long)s->t1l_batch_misses_le56);
    fprintf(fp, "t1l_batch_samegen_coll=%llu\n", (unsigned long long)s->t1l_batch_samegen_coll);
    fprintf(fp, "t1l_batch_samebatch_dup=%llu\n", (unsigned long long)s->t1l_batch_samebatch_dup);
    fprintf(fp, "t1l_pp_calls=%llu\n", (unsigned long long)s->t1l_pp_calls);
    fprintf(fp, "t1l_pp_hits=%llu\n", (unsigned long long)s->t1l_pp_hits);
    fprintf(fp, "t1l_pp_misses=%llu\n", (unsigned long long)s->t1l_pp_misses);
    fprintf(fp, "l2_calls_all=%llu\n", (unsigned long long)s->l2_calls_all);
    fprintf(fp, "l2_probe_all=%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->l2_probe_all[0], (unsigned long long)s->l2_probe_all[1],
            (unsigned long long)s->l2_probe_all[2], (unsigned long long)s->l2_probe_all[3]);
    fprintf(fp, "l2_probe_sum_all=%llu\n", (unsigned long long)s->l2_probe_sum_all);
    fprintf(fp, "l2_probe_max_all=%llu\n", (unsigned long long)s->l2_probe_max_all);
    fprintf(fp, "l2_calls_t1l=%llu\n", (unsigned long long)s->l2_calls_t1l);
    fprintf(fp, "l2_probe_t1l=%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->l2_probe_t1l[0], (unsigned long long)s->l2_probe_t1l[1],
            (unsigned long long)s->l2_probe_t1l[2], (unsigned long long)s->l2_probe_t1l[3]);
    fprintf(fp, "l2_probe_sum_t1l=%llu\n", (unsigned long long)s->l2_probe_sum_t1l);
    fprintf(fp, "l2_probe_max_t1l=%llu\n", (unsigned long long)s->l2_probe_max_t1l);
    fprintf(fp, "l2_found_t1l=%llu\n", (unsigned long long)s->l2_found_t1l);
    fprintf(fp, "l2_inserted_t1l=%llu\n", (unsigned long long)s->l2_inserted_t1l);
    fprintf(fp, "l2_calls_t1l_pp=%llu\n", (unsigned long long)s->l2_calls_t1l_pp);
    fprintf(fp, "l2_probe_t1l_pp=%llu,%llu,%llu,%llu\n",
            (unsigned long long)s->l2_probe_t1l_pp[0], (unsigned long long)s->l2_probe_t1l_pp[1],
            (unsigned long long)s->l2_probe_t1l_pp[2], (unsigned long long)s->l2_probe_t1l_pp[3]);

    fprintf(fp, "c64_chunks_total=%llu\n", (unsigned long long)s->c64_chunks_total);
    fprintf(fp, "c64_dec_blk_taken=%llu\n", (unsigned long long)s->c64_dec_blk_taken);
    fprintf(fp, "c64_dec_blk_ints=%llu\n", (unsigned long long)s->c64_dec_blk_ints);
    fprintf(fp, "c64_chunks_any_int=%llu\n", (unsigned long long)s->c64_chunks_any_int);
    fprintf(fp, "c64_chunks_i1=%llu\n", (unsigned long long)s->c64_chunks_i1);
    fprintf(fp, "c64_chunks_r1=%llu\n", (unsigned long long)s->c64_chunks_r1);
    fprintf(fp, "c64_chunks_i2=%llu\n", (unsigned long long)s->c64_chunks_i2);
    fprintf(fp, "c64_chunks_i3=%llu\n", (unsigned long long)s->c64_chunks_i3);
    fprintf(fp, "c64_chunks_i4=%llu\n", (unsigned long long)s->c64_chunks_i4);
    fprintf(fp, "c64_tok_int1=%llu\n", (unsigned long long)s->c64_tok_int1);
    fprintf(fp, "c64_tok_int2=%llu\n", (unsigned long long)s->c64_tok_int2);
    fprintf(fp, "c64_tok_int3=%llu\n", (unsigned long long)s->c64_tok_int3);
    fprintf(fp, "c64_tok_int4p=%llu\n", (unsigned long long)s->c64_tok_int4p);
    fprintf(fp, "c64_id8_gt32=%llu\n", (unsigned long long)s->c64_id8_gt32);
    fprintf(fp, "c64_id24_gt32=%llu\n", (unsigned long long)s->c64_id24_gt32);
    fprintf(fp, "ints_batch_calls=%llu\n", (unsigned long long)s->ints_batch_calls);
    fprintf(fp, "ints_hex16_toks=%llu\n", (unsigned long long)s->ints_hex16_toks);
    fprintf(fp, "ints_slow_ext_calls=%llu\n", (unsigned long long)s->ints_slow_ext_calls);

    fprintf(fp, "mm_calls=%llu\n", (unsigned long long)s->mm_calls);
    fprintf(fp, "mm_calls_zero_marked=%llu\n", (unsigned long long)s->mm_calls_zero_marked);
    fprintf(fp, "mm_calls_no_unit_defines=%llu\n", (unsigned long long)s->mm_calls_no_unit_defines);
    fprintf(fp, "mm_toks_scanned=%llu\n", (unsigned long long)s->mm_toks_scanned);
    fprintf(fp, "mm_chunks64=%llu\n", (unsigned long long)s->mm_chunks64);
    fprintf(fp, "mm_chunks_with_id=%llu\n", (unsigned long long)s->mm_chunks_with_id);
    fprintf(fp, "mm_id_toks_checked=%llu\n", (unsigned long long)s->mm_id_toks_checked);
    fprintf(fp, "mm_chunks_hit=%llu\n", (unsigned long long)s->mm_chunks_hit);
    fprintf(fp, "mm_toks_marked=%llu\n", (unsigned long long)s->mm_toks_marked);
    fprintf(fp, "mm_marked_obj=%llu\n", (unsigned long long)s->mm_marked_obj);
    fprintf(fp, "mm_marked_func_lparen=%llu\n", (unsigned long long)s->mm_marked_func_lparen);
    fprintf(fp, "mm_marked_func_nolparen=%llu\n", (unsigned long long)s->mm_marked_func_nolparen);
    fprintf(fp, "mm_pp_expanded_top=%llu\n", (unsigned long long)s->mm_pp_expanded_top);
    fprintf(fp, "mm_pp_expanded_tag7=%llu\n", (unsigned long long)s->mm_pp_expanded_tag7);
    fprintf(fp, "mm_pp_not_expanded_func=%llu\n", (unsigned long long)s->mm_pp_not_expanded_func);
    fprintf(fp, "mm_pp_not_expanded_other=%llu\n", (unsigned long long)s->mm_pp_not_expanded_other);
    fprintf(fp, "=== WF_FE_PROBE_END ===\n");
}

#endif
