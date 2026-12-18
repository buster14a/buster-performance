#ifndef BUSTER_V35B_PROBE_H
#define BUSTER_V35B_PROBE_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

typedef struct WfV35bGran WfV35bGran;
struct WfV35bGran
{
    uint64_t chunks_total;
    uint64_t chunks_full;
    uint64_t chunks_zero_mac;
    uint64_t chunks_full_zero_mac;
    uint64_t chunks_inplace;
    uint64_t chunks_full_inplace;
    uint64_t toks_total;
    uint64_t toks_zero_mac;
    uint64_t toks_inplace;
};

// Run-length buckets:
// 0:0, 1:1..15, 2:16..63, 3:64..255, 4:256..1023, 5:1024..4095, 6:4096..16383, 7:16384..49151, 8:>=49152
#define V35B_RL_BUCKETS 9u
// Hard-exit prefix b buckets: 0:0, 1:1..7, 2:8..15, 3:16..31, 4:32..63
#define V35B_B_BUCKETS 5u

typedef struct WfV35bProbe WfV35bProbe;
struct WfV35bProbe
{
    uint64_t units_compiled;

    // Granularity stats: 0=64, 1=256, 2=1024, 3=4096
    WfV35bGran gran[4];

    // Round-level (every INTERN->PP raw slice)
    uint64_t rounds_total;
    uint64_t rounds_use_raw;
    uint64_t rounds_non_raw;
    uint64_t rounds_fill0;
    uint64_t rounds_use_raw_fill0;
    uint64_t rounds_zero_mac;
    uint64_t rounds_zero_mac_fill0;
    uint64_t rounds_inplace;
    uint64_t rounds_inplace_fill0;
    uint64_t round_toks_total;
    uint64_t round_toks_use_raw;
    uint64_t round_toks_non_raw;
    uint64_t round_toks_fill0;
    uint64_t round_toks_zero_mac;
    uint64_t round_toks_zero_mac_fill0;
    uint64_t round_toks_inplace;
    uint64_t round_toks_inplace_fill0;
    uint64_t round_mac_toks;
    uint64_t round_tag23_toks;
    uint64_t round_resize_mac_toks;

    // Leading/trailing macro-free & inplace-safe spans per round
    uint64_t lead_zero_mac_toks;
    uint64_t trail_zero_mac_toks; // only for macro-bearing rounds (excl. lead)
    uint64_t lead_inplace_toks;
    uint64_t trail_inplace_toks;  // only for resize-bearing rounds (excl. lead)
    // Copy-cost models over round tokens:
    uint64_t copy_model_stock_commit;    // sum(n) on use_raw + detach_tail on non_raw
    uint64_t copy_model_swap_zero_mac;   // 0 on fill0 zero_mac, else n
    uint64_t copy_model_swap_inplace;    // 0 on fill0 inplace, else n
    uint64_t copy_model_inplace_detach;  // 0 if inplace, else 2*(n - first_resize)
    uint64_t copy_model_hybrid_swap;     // 0 if inplace, else (fill0 ? min(n, 2*(n-first_resize)) : min(2*(n-first_resize), ...))
    uint64_t copy_model_prefix_suffix_oracle; // interior [first_resize..last_resize] only

    // Contiguous run-length distributions (strictly zero-mac, and inplace-safe)
    uint64_t rl_zmac_cnt[V35B_RL_BUCKETS];
    uint64_t rl_zmac_toks[V35B_RL_BUCKETS];
    uint64_t rl_zmac_max;
    uint64_t rl_inp_cnt[V35B_RL_BUCKETS];
    uint64_t rl_inp_toks[V35B_RL_BUCKETS];
    uint64_t rl_inp_max;

    // Assembled full-tile stats (49,152-token target, entering STRUCT)
    uint64_t tiles_total;
    uint64_t tiles_full_49k;       // raw_toks >= 49152 or out_toks >= 49152
    uint64_t tiles_zero_mac;       // zero WF_TOK_MACRO_IDENT across ALL rounds in tile
    uint64_t tiles_inplace;        // zero resize macros across ALL rounds in tile
    uint64_t tiles_single_round;   // exactly 1 PP round fed the tile
    uint64_t tiles_single_round_zero_mac;
    uint64_t tiles_single_round_inplace;
    uint64_t tile_raw_toks_total;
    uint64_t tile_out_toks_total;
    uint64_t tile_raw_toks_zero_mac;
    uint64_t tile_out_toks_zero_mac;
    uint64_t tile_raw_toks_inplace;
    uint64_t tile_out_toks_inplace;
    uint64_t tile_out_hist[V35B_RL_BUCKETS];
    uint64_t tile_rounds_hist[6];  // 0:0, 1:1, 2:2, 3:3..4, 4:5..16, 5:>16

    // Current in-progress tile accumulators
    uint32_t cur_tile_rounds;
    uint32_t cur_tile_raw_toks;
    uint32_t cur_tile_mac_toks;
    uint32_t cur_tile_resize_toks;
    uint32_t cur_tile_hdr_replays;
    bool cur_tile_had_defer_in;

    // Raw-to-tile & expand_tile execution counters
    uint64_t raw_calls;
    uint64_t raw_from_detach_calls;
    uint64_t raw_rec_calls;
    uint64_t raw_rec_toks_in;
    uint64_t raw_toks_in;
    uint64_t raw_toks_out;
    uint64_t raw_lit_toks_committed;
    uint64_t raw_spill_lit_toks;

    // #5222 Window & re-copy counters in wf_pp_expand_raw_to_tile
    uint64_t win_total;
    uint64_t win_full64;
    uint64_t win_tail;
    uint64_t win_fast_arm;
    uint64_t win_spill_arm;
    uint64_t win_clean;            // m_left == 0 in fast arm
    uint64_t win_tag23_only;       // m_left != 0, finished all in-window
    uint64_t win_hard_exit;        // took goto dispatch_macro from fast arm
    uint64_t win_hard_exit_full64;
    uint64_t win_hard_exit_tail;
    uint64_t win_spec_len_sum;     // sum(win_len) on fast arm
    uint64_t win_spec_64_sum;      // win_fast_arm * 64 (actual SIMD vector slots written)
    uint64_t hard_b_sum;           // sum(b) committed before hard macro
    uint64_t hard_b_hist[V35B_B_BUCKETS];
    uint64_t hard_wasted_suffix;   // sum(win_len - b) overwritten/abandoned
    uint64_t hard_wasted_64;       // sum(64 - b) SIMD vector lanes abandoned
    uint64_t hard_reenter_same_win;
    uint64_t hard_past_win;
    uint64_t hard_deferred;
    uint64_t hard_recopied_toks;   // sum(win_end - next_i) when next_i < win_end
    uint64_t hard_recopied_full64; // same restricted to win_len == 64
    uint64_t hard_consumed_in_toks;

    // Macro stop breakdown: [0]=count, [1]=in_toks, [2]=out_toks
    uint64_t mac_tag23_inwin[3];
    uint64_t mac_tag1_empty[3];
    uint64_t mac_tag23_disp[3];
    uint64_t mac_tag4_func_empty[3];
    uint64_t mac_tag5_func_flat[3];
    uint64_t mac_tag6_obj_flat[3];
    uint64_t mac_tag7_burst[3];
    uint64_t mac_tag8_patch[3];
    uint64_t mac_slow_total[3];
    uint64_t mac_slow_mid0[3];
    uint64_t mac_slow_empty[3];
    uint64_t mac_slow_single[3];
    uint64_t mac_slow_dyn[3];
    uint64_t mac_slow_func_nocall[3];
    uint64_t mac_slow_func_empty[3];
    uint64_t mac_slow_cm5_obj[3];
    uint64_t mac_slow_cm5_func[3];
    uint64_t mac_slow_cm4_empty[3];
    uint64_t mac_slow_cm7_obj[3];
    uint64_t mac_slow_cm7_fast[3];
    uint64_t mac_slow_cm7_slow[3];
    uint64_t mac_slow_cm38_xobj[3];
    uint64_t mac_slow_cm38_xfunc[3];
    uint64_t mac_slow_prosser[3];
    uint64_t mac_slow_defer;

    // wf_pp_expand_tile & detach_tail
    uint64_t et_calls;
    uint64_t et_toks_in;
    uint64_t et_zero_detach_calls;
    uint64_t et_zero_detach_toks;
    uint64_t et_tag23_inplace_stops;
    uint64_t et_detach_calls;
    uint64_t et_detach_prefix_toks;
    uint64_t et_detach_copied_toks;
    bool in_expand_tile_detach;

    // Header replay & directives
    uint64_t hdr_replay_calls;
    uint64_t hdr_replay_toks_out;
    uint64_t hdr_cont_calls;
    uint64_t hdr_cont_toks_out;
    uint64_t dir_calls;
    uint64_t if_eval_cold_calls;
    uint64_t inc_impl_calls;

    // Inter-tile carry-over waste in wf_compile_memory
    uint64_t carry_lower_events;
    uint64_t carry_lower_toks;
    uint64_t carry_defer_events;
    uint64_t carry_defer_toks;
    uint64_t tile_grow_events;
};

static WfV35bProbe g_v35b;

static inline uint32_t v35b_rl_bucket(uint32_t len)
{
    uint32_t b = 8u;
    if (len == 0u) b = 0u;
    else if (len < 16u) b = 1u;
    else if (len < 64u) b = 2u;
    else if (len < 256u) b = 3u;
    else if (len < 1024u) b = 4u;
    else if (len < 4096u) b = 5u;
    else if (len < 16384u) b = 6u;
    else if (len < 49152u) b = 7u;
    return b;
}

static inline uint32_t v35b_b_bucket(uint32_t x)
{
    uint32_t b = 4u;
    if (x == 0u) b = 0u;
    else if (x < 8u) b = 1u;
    else if (x < 16u) b = 2u;
    else if (x < 32u) b = 3u;
    return b;
}

static void v35b_observe_round(
    const WfEngine* eng, const uint8_t* kinds, const uint32_t* datas,
    uint32_t n, bool is_use_raw, uint32_t fill_before)
{
    if (n == 0u)
    {
        return;
    }
    const bool fill0 = (fill_before == 0u);
    g_v35b.rounds_total += 1u;
    g_v35b.round_toks_total += n;
    if (is_use_raw)
    {
        g_v35b.rounds_use_raw += 1u;
        g_v35b.round_toks_use_raw += n;
    }
    else
    {
        g_v35b.rounds_non_raw += 1u;
        g_v35b.round_toks_non_raw += n;
    }
    if (fill0)
    {
        g_v35b.rounds_fill0 += 1u;
        g_v35b.round_toks_fill0 += n;
        if (is_use_raw)
        {
            g_v35b.rounds_use_raw_fill0 += 1u;
        }
    }

    const WfMacFast* const mac_fast_id = eng->mac_fast_id;
    const bool rec_mode = (((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on) != 0u);

    uint32_t mac_cnt = 0u;
    uint32_t tag23_cnt = 0u;
    uint32_t resize_cnt = 0u;
    uint32_t first_mac = UINT32_MAX;
    uint32_t last_mac = 0u;
    uint32_t first_resize = UINT32_MAX;
    uint32_t last_resize = 0u;

    uint32_t cur_zmac_run = 0u;
    uint32_t cur_inp_run = 0u;

    static const uint32_t gs[4] = { 64u, 256u, 1024u, 4096u };
    uint32_t g_mac[4] = { 0u, 0u, 0u, 0u };
    uint32_t g_res[4] = { 0u, 0u, 0u, 0u };

    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const bool is_mac = (kinds[i] == WF_TOK_MACRO_IDENT);
        bool is_resize = false;
        if (is_mac)
        {
            mac_cnt += 1u;
            if (first_mac == UINT32_MAX) first_mac = i;
            last_mac = i;

            bool is_tag23_ok = false;
            if (!rec_mode && !eng->pp_baked_lazy)
            {
                uint64_t mf64 = 0u;
                memcpy(&mf64, &mac_fast_id[datas[i]], sizeof(mf64));
                const uint32_t tag = (uint32_t)(uint8_t)mf64;
                if (tag == 2u)
                {
                    is_tag23_ok = true;
                }
                else if (tag == 3u)
                {
                    const uint32_t td = (uint32_t)(mf64 >> 32);
                    if (!(td < BUSTER_WF_MAX_IDENTS && (((eng->is_macro_bits[td >> 6] >> (td & 63u)) & 1u) != 0u)))
                    {
                        is_tag23_ok = true;
                    }
                }
            }
            if (is_tag23_ok)
            {
                tag23_cnt += 1u;
            }
            else
            {
                is_resize = true;
                resize_cnt += 1u;
                if (first_resize == UINT32_MAX) first_resize = i;
                last_resize = i;
            }
        }

        if (!is_mac)
        {
            cur_zmac_run += 1u;
        }
        else
        {
            const uint32_t bk = v35b_rl_bucket(cur_zmac_run);
            g_v35b.rl_zmac_cnt[bk] += 1u;
            g_v35b.rl_zmac_toks[bk] += cur_zmac_run;
            if (cur_zmac_run > g_v35b.rl_zmac_max) g_v35b.rl_zmac_max = cur_zmac_run;
            cur_zmac_run = 0u;
        }

        if (!is_resize)
        {
            cur_inp_run += 1u;
        }
        else
        {
            const uint32_t bk = v35b_rl_bucket(cur_inp_run);
            g_v35b.rl_inp_cnt[bk] += 1u;
            g_v35b.rl_inp_toks[bk] += cur_inp_run;
            if (cur_inp_run > g_v35b.rl_inp_max) g_v35b.rl_inp_max = cur_inp_run;
            cur_inp_run = 0u;
        }

        for (uint32_t gi = 0u; gi < 4u; gi += 1u)
        {
            if (is_mac) g_mac[gi] += 1u;
            if (is_resize) g_res[gi] += 1u;
            const uint32_t G = gs[gi];
            const uint32_t pos_in_g = (i & (G - 1u)) + 1u;
            if (pos_in_g == G || i + 1u == n)
            {
                const bool is_full = (pos_in_g == G);
                g_v35b.gran[gi].chunks_total += 1u;
                g_v35b.gran[gi].toks_total += pos_in_g;
                if (is_full) g_v35b.gran[gi].chunks_full += 1u;
                if (g_mac[gi] == 0u)
                {
                    g_v35b.gran[gi].chunks_zero_mac += 1u;
                    g_v35b.gran[gi].toks_zero_mac += pos_in_g;
                    if (is_full) g_v35b.gran[gi].chunks_full_zero_mac += 1u;
                }
                if (g_res[gi] == 0u)
                {
                    g_v35b.gran[gi].chunks_inplace += 1u;
                    g_v35b.gran[gi].toks_inplace += pos_in_g;
                    if (is_full) g_v35b.gran[gi].chunks_full_inplace += 1u;
                }
                g_mac[gi] = 0u;
                g_res[gi] = 0u;
            }
        }
    }

    // Flush trailing runs
    {
        const uint32_t bk = v35b_rl_bucket(cur_zmac_run);
        g_v35b.rl_zmac_cnt[bk] += 1u;
        g_v35b.rl_zmac_toks[bk] += cur_zmac_run;
        if (cur_zmac_run > g_v35b.rl_zmac_max) g_v35b.rl_zmac_max = cur_zmac_run;
    }
    {
        const uint32_t bk = v35b_rl_bucket(cur_inp_run);
        g_v35b.rl_inp_cnt[bk] += 1u;
        g_v35b.rl_inp_toks[bk] += cur_inp_run;
        if (cur_inp_run > g_v35b.rl_inp_max) g_v35b.rl_inp_max = cur_inp_run;
    }

    g_v35b.round_mac_toks += mac_cnt;
    g_v35b.round_tag23_toks += tag23_cnt;
    g_v35b.round_resize_mac_toks += resize_cnt;

    if (mac_cnt == 0u)
    {
        g_v35b.rounds_zero_mac += 1u;
        g_v35b.round_toks_zero_mac += n;
        if (fill0)
        {
            g_v35b.rounds_zero_mac_fill0 += 1u;
            g_v35b.round_toks_zero_mac_fill0 += n;
        }
        g_v35b.lead_zero_mac_toks += n;
    }
    else
    {
        g_v35b.lead_zero_mac_toks += first_mac;
        g_v35b.trail_zero_mac_toks += (n - 1u - last_mac);
    }

    if (resize_cnt == 0u)
    {
        g_v35b.rounds_inplace += 1u;
        g_v35b.round_toks_inplace += n;
        if (fill0)
        {
            g_v35b.rounds_inplace_fill0 += 1u;
            g_v35b.round_toks_inplace_fill0 += n;
        }
        g_v35b.lead_inplace_toks += n;
    }
    else
    {
        g_v35b.lead_inplace_toks += first_resize;
        g_v35b.trail_inplace_toks += (n - 1u - last_resize);
    }

    // Copy-cost models (in tokens copied alt<->tile):
    const uint64_t stock_c = is_use_raw ? (uint64_t)n : (resize_cnt == 0u ? 0u : (uint64_t)2u * (n - first_resize));
    g_v35b.copy_model_stock_commit += stock_c;
    g_v35b.copy_model_swap_zero_mac += (fill0 && mac_cnt == 0u) ? 0u : stock_c;
    g_v35b.copy_model_swap_inplace += (fill0 && resize_cnt == 0u) ? 0u : stock_c;
    const uint64_t inp_det = (resize_cnt == 0u) ? 0u : (uint64_t)2u * (n - first_resize);
    g_v35b.copy_model_inplace_detach += inp_det;
    uint64_t hyb = inp_det;
    if (resize_cnt != 0u && fill0 && (uint64_t)n < hyb)
    {
        hyb = (uint64_t)n;
    }
    g_v35b.copy_model_hybrid_swap += hyb;
    g_v35b.copy_model_prefix_suffix_oracle += (resize_cnt == 0u) ? 0u : (uint64_t)(last_resize - first_resize + 1u);

    // Accumulate into current tile
    g_v35b.cur_tile_rounds += 1u;
    g_v35b.cur_tile_raw_toks += n;
    g_v35b.cur_tile_mac_toks += mac_cnt;
    g_v35b.cur_tile_resize_toks += resize_cnt;
}

static void v35b_finish_tile(uint32_t lower_end)
{
    g_v35b.tiles_total += 1u;
    g_v35b.tile_raw_toks_total += g_v35b.cur_tile_raw_toks;
    g_v35b.tile_out_toks_total += lower_end;
    if (g_v35b.cur_tile_raw_toks >= 49152u || lower_end >= 49152u)
    {
        g_v35b.tiles_full_49k += 1u;
    }
    const bool zmac = (g_v35b.cur_tile_mac_toks == 0u && g_v35b.cur_tile_hdr_replays == 0u && !g_v35b.cur_tile_had_defer_in);
    const bool inp = (g_v35b.cur_tile_resize_toks == 0u && g_v35b.cur_tile_hdr_replays == 0u && !g_v35b.cur_tile_had_defer_in);
    if (zmac)
    {
        g_v35b.tiles_zero_mac += 1u;
        g_v35b.tile_raw_toks_zero_mac += g_v35b.cur_tile_raw_toks;
        g_v35b.tile_out_toks_zero_mac += lower_end;
    }
    if (inp)
    {
        g_v35b.tiles_inplace += 1u;
        g_v35b.tile_raw_toks_inplace += g_v35b.cur_tile_raw_toks;
        g_v35b.tile_out_toks_inplace += lower_end;
    }
    if (g_v35b.cur_tile_rounds == 1u && g_v35b.cur_tile_hdr_replays == 0u)
    {
        g_v35b.tiles_single_round += 1u;
        if (zmac) g_v35b.tiles_single_round_zero_mac += 1u;
        if (inp) g_v35b.tiles_single_round_inplace += 1u;
    }
    g_v35b.tile_out_hist[v35b_rl_bucket(lower_end)] += 1u;
    const uint32_t r = g_v35b.cur_tile_rounds;
    const uint32_t rb = (r == 0u) ? 0u : (r == 1u ? 1u : (r == 2u ? 2u : (r <= 4u ? 3u : (r <= 16u ? 4u : 5u))));
    g_v35b.tile_rounds_hist[rb] += 1u;

    g_v35b.cur_tile_rounds = 0u;
    g_v35b.cur_tile_raw_toks = 0u;
    g_v35b.cur_tile_mac_toks = 0u;
    g_v35b.cur_tile_resize_toks = 0u;
    g_v35b.cur_tile_hdr_replays = 0u;
    g_v35b.cur_tile_had_defer_in = false;
}

static void v35b_dump_report(FILE* f)
{
    const WfV35bProbe* const p = &g_v35b;
    fprintf(f, "V35B_BEGIN\n");
    fprintf(f, "units_compiled=%llu\n", (unsigned long long)p->units_compiled);
    static const uint32_t gs[4] = { 64u, 256u, 1024u, 4096u };
    for (uint32_t gi = 0u; gi < 4u; gi += 1u)
    {
        const WfV35bGran* g = &p->gran[gi];
        fprintf(f, "gran_%u chunks_total=%llu chunks_full=%llu chunks_zero_mac=%llu chunks_full_zero_mac=%llu chunks_inplace=%llu chunks_full_inplace=%llu toks_total=%llu toks_zero_mac=%llu toks_inplace=%llu\n",
                gs[gi],
                (unsigned long long)g->chunks_total, (unsigned long long)g->chunks_full,
                (unsigned long long)g->chunks_zero_mac, (unsigned long long)g->chunks_full_zero_mac,
                (unsigned long long)g->chunks_inplace, (unsigned long long)g->chunks_full_inplace,
                (unsigned long long)g->toks_total, (unsigned long long)g->toks_zero_mac, (unsigned long long)g->toks_inplace);
    }
    fprintf(f, "rounds total=%llu use_raw=%llu non_raw=%llu fill0=%llu use_raw_fill0=%llu zero_mac=%llu zero_mac_fill0=%llu inplace=%llu inplace_fill0=%llu\n",
            (unsigned long long)p->rounds_total, (unsigned long long)p->rounds_use_raw, (unsigned long long)p->rounds_non_raw,
            (unsigned long long)p->rounds_fill0, (unsigned long long)p->rounds_use_raw_fill0,
            (unsigned long long)p->rounds_zero_mac, (unsigned long long)p->rounds_zero_mac_fill0,
            (unsigned long long)p->rounds_inplace, (unsigned long long)p->rounds_inplace_fill0);
    fprintf(f, "round_toks total=%llu use_raw=%llu non_raw=%llu fill0=%llu zero_mac=%llu zero_mac_fill0=%llu inplace=%llu inplace_fill0=%llu mac=%llu tag23=%llu resize=%llu\n",
            (unsigned long long)p->round_toks_total, (unsigned long long)p->round_toks_use_raw, (unsigned long long)p->round_toks_non_raw,
            (unsigned long long)p->round_toks_fill0, (unsigned long long)p->round_toks_zero_mac, (unsigned long long)p->round_toks_zero_mac_fill0,
            (unsigned long long)p->round_toks_inplace, (unsigned long long)p->round_toks_inplace_fill0,
            (unsigned long long)p->round_mac_toks, (unsigned long long)p->round_tag23_toks, (unsigned long long)p->round_resize_mac_toks);
    fprintf(f, "spans lead_zmac=%llu trail_zmac=%llu lead_inp=%llu trail_inp=%llu\n",
            (unsigned long long)p->lead_zero_mac_toks, (unsigned long long)p->trail_zero_mac_toks,
            (unsigned long long)p->lead_inplace_toks, (unsigned long long)p->trail_inplace_toks);
    fprintf(f, "copy_models stock_commit=%llu swap_zmac=%llu swap_inp=%llu inp_detach=%llu hybrid_swap=%llu prefix_suffix_oracle=%llu\n",
            (unsigned long long)p->copy_model_stock_commit, (unsigned long long)p->copy_model_swap_zero_mac,
            (unsigned long long)p->copy_model_swap_inplace, (unsigned long long)p->copy_model_inplace_detach,
            (unsigned long long)p->copy_model_hybrid_swap, (unsigned long long)p->copy_model_prefix_suffix_oracle);
    fprintf(f, "rl_zmac_max=%llu", (unsigned long long)p->rl_zmac_max);
    for (uint32_t i = 0u; i < V35B_RL_BUCKETS; i += 1u) fprintf(f, " b%u=%llu/%llu", i, (unsigned long long)p->rl_zmac_cnt[i], (unsigned long long)p->rl_zmac_toks[i]);
    fprintf(f, "\n");
    fprintf(f, "rl_inp_max=%llu", (unsigned long long)p->rl_inp_max);
    for (uint32_t i = 0u; i < V35B_RL_BUCKETS; i += 1u) fprintf(f, " b%u=%llu/%llu", i, (unsigned long long)p->rl_inp_cnt[i], (unsigned long long)p->rl_inp_toks[i]);
    fprintf(f, "\n");
    fprintf(f, "tiles total=%llu full_49k=%llu zero_mac=%llu inplace=%llu single_round=%llu single_round_zmac=%llu single_round_inp=%llu raw_toks=%llu out_toks=%llu raw_zmac=%llu out_zmac=%llu raw_inp=%llu out_inp=%llu\n",
            (unsigned long long)p->tiles_total, (unsigned long long)p->tiles_full_49k,
            (unsigned long long)p->tiles_zero_mac, (unsigned long long)p->tiles_inplace,
            (unsigned long long)p->tiles_single_round, (unsigned long long)p->tiles_single_round_zero_mac, (unsigned long long)p->tiles_single_round_inplace,
            (unsigned long long)p->tile_raw_toks_total, (unsigned long long)p->tile_out_toks_total,
            (unsigned long long)p->tile_raw_toks_zero_mac, (unsigned long long)p->tile_out_toks_zero_mac,
            (unsigned long long)p->tile_raw_toks_inplace, (unsigned long long)p->tile_out_toks_inplace);
    fprintf(f, "tile_rounds_hist");
    for (uint32_t i = 0u; i < 6u; i += 1u) fprintf(f, " r%u=%llu", i, (unsigned long long)p->tile_rounds_hist[i]);
    fprintf(f, "\n");
    fprintf(f, "tile_out_hist");
    for (uint32_t i = 0u; i < V35B_RL_BUCKETS; i += 1u) fprintf(f, " h%u=%llu", i, (unsigned long long)p->tile_out_hist[i]);
    fprintf(f, "\n");
    fprintf(f, "raw_exec calls=%llu from_detach=%llu rec_calls=%llu rec_toks=%llu toks_in=%llu toks_out=%llu lit_committed=%llu spill_lit=%llu\n",
            (unsigned long long)p->raw_calls, (unsigned long long)p->raw_from_detach_calls,
            (unsigned long long)p->raw_rec_calls, (unsigned long long)p->raw_rec_toks_in,
            (unsigned long long)p->raw_toks_in, (unsigned long long)p->raw_toks_out,
            (unsigned long long)p->raw_lit_toks_committed, (unsigned long long)p->raw_spill_lit_toks);
    fprintf(f, "win5222 total=%llu full64=%llu tail=%llu fast_arm=%llu spill_arm=%llu clean=%llu tag23_only=%llu hard_exit=%llu hard_full64=%llu hard_tail=%llu spec_len=%llu spec_64=%llu\n",
            (unsigned long long)p->win_total, (unsigned long long)p->win_full64, (unsigned long long)p->win_tail,
            (unsigned long long)p->win_fast_arm, (unsigned long long)p->win_spill_arm,
            (unsigned long long)p->win_clean, (unsigned long long)p->win_tag23_only,
            (unsigned long long)p->win_hard_exit, (unsigned long long)p->win_hard_exit_full64, (unsigned long long)p->win_hard_exit_tail,
            (unsigned long long)p->win_spec_len_sum, (unsigned long long)p->win_spec_64_sum);
    fprintf(f, "hard5222 b_sum=%llu wasted_suffix=%llu wasted_64=%llu reenter=%llu past_win=%llu deferred=%llu recopied=%llu recopied_full64=%llu consumed_in=%llu",
            (unsigned long long)p->hard_b_sum, (unsigned long long)p->hard_wasted_suffix, (unsigned long long)p->hard_wasted_64,
            (unsigned long long)p->hard_reenter_same_win, (unsigned long long)p->hard_past_win, (unsigned long long)p->hard_deferred,
            (unsigned long long)p->hard_recopied_toks, (unsigned long long)p->hard_recopied_full64, (unsigned long long)p->hard_consumed_in_toks);
    for (uint32_t i = 0u; i < V35B_B_BUCKETS; i += 1u) fprintf(f, " bh%u=%llu", i, (unsigned long long)p->hard_b_hist[i]);
    fprintf(f, "\n");
    fprintf(f, "mac_tag23_inwin=%llu/%llu/%llu\n", (unsigned long long)p->mac_tag23_inwin[0], (unsigned long long)p->mac_tag23_inwin[1], (unsigned long long)p->mac_tag23_inwin[2]);
    fprintf(f, "mac_tag1_empty=%llu/%llu/%llu\n", (unsigned long long)p->mac_tag1_empty[0], (unsigned long long)p->mac_tag1_empty[1], (unsigned long long)p->mac_tag1_empty[2]);
    fprintf(f, "mac_tag23_disp=%llu/%llu/%llu\n", (unsigned long long)p->mac_tag23_disp[0], (unsigned long long)p->mac_tag23_disp[1], (unsigned long long)p->mac_tag23_disp[2]);
    fprintf(f, "mac_tag4_func_empty=%llu/%llu/%llu\n", (unsigned long long)p->mac_tag4_func_empty[0], (unsigned long long)p->mac_tag4_func_empty[1], (unsigned long long)p->mac_tag4_func_empty[2]);
    fprintf(f, "mac_tag5_func_flat=%llu/%llu/%llu\n", (unsigned long long)p->mac_tag5_func_flat[0], (unsigned long long)p->mac_tag5_func_flat[1], (unsigned long long)p->mac_tag5_func_flat[2]);
    fprintf(f, "mac_tag6_obj_flat=%llu/%llu/%llu\n", (unsigned long long)p->mac_tag6_obj_flat[0], (unsigned long long)p->mac_tag6_obj_flat[1], (unsigned long long)p->mac_tag6_obj_flat[2]);
    fprintf(f, "mac_tag7_burst=%llu/%llu/%llu\n", (unsigned long long)p->mac_tag7_burst[0], (unsigned long long)p->mac_tag7_burst[1], (unsigned long long)p->mac_tag7_burst[2]);
    fprintf(f, "mac_tag8_patch=%llu/%llu/%llu\n", (unsigned long long)p->mac_tag8_patch[0], (unsigned long long)p->mac_tag8_patch[1], (unsigned long long)p->mac_tag8_patch[2]);
    fprintf(f, "mac_slow_total=%llu/%llu/%llu\n", (unsigned long long)p->mac_slow_total[0], (unsigned long long)p->mac_slow_total[1], (unsigned long long)p->mac_slow_total[2]);
    fprintf(f, "mac_slow_detail mid0=%llu empty=%llu single=%llu dyn=%llu fn_nocall=%llu fn_empty=%llu cm5_obj=%llu/%llu cm5_fn=%llu/%llu cm4=%llu cm7_obj=%llu/%llu cm7_fast=%llu/%llu cm7_slow=%llu/%llu xobj=%llu/%llu xfn=%llu/%llu prosser=%llu/%llu defer=%llu\n",
            (unsigned long long)p->mac_slow_mid0[0], (unsigned long long)p->mac_slow_empty[0],
            (unsigned long long)p->mac_slow_single[0], (unsigned long long)p->mac_slow_dyn[0],
            (unsigned long long)p->mac_slow_func_nocall[0], (unsigned long long)p->mac_slow_func_empty[0],
            (unsigned long long)p->mac_slow_cm5_obj[0], (unsigned long long)p->mac_slow_cm5_obj[2],
            (unsigned long long)p->mac_slow_cm5_func[0], (unsigned long long)p->mac_slow_cm5_func[2],
            (unsigned long long)p->mac_slow_cm4_empty[0],
            (unsigned long long)p->mac_slow_cm7_obj[0], (unsigned long long)p->mac_slow_cm7_obj[2],
            (unsigned long long)p->mac_slow_cm7_fast[0], (unsigned long long)p->mac_slow_cm7_fast[2],
            (unsigned long long)p->mac_slow_cm7_slow[0], (unsigned long long)p->mac_slow_cm7_slow[2],
            (unsigned long long)p->mac_slow_cm38_xobj[0], (unsigned long long)p->mac_slow_cm38_xobj[2],
            (unsigned long long)p->mac_slow_cm38_xfunc[0], (unsigned long long)p->mac_slow_cm38_xfunc[2],
            (unsigned long long)p->mac_slow_prosser[0], (unsigned long long)p->mac_slow_prosser[2],
            (unsigned long long)p->mac_slow_defer);
    fprintf(f, "expand_tile calls=%llu toks_in=%llu zero_det_calls=%llu zero_det_toks=%llu tag23_inp=%llu det_calls=%llu det_prefix=%llu det_copied=%llu\n",
            (unsigned long long)p->et_calls, (unsigned long long)p->et_toks_in,
            (unsigned long long)p->et_zero_detach_calls, (unsigned long long)p->et_zero_detach_toks,
            (unsigned long long)p->et_tag23_inplace_stops, (unsigned long long)p->et_detach_calls,
            (unsigned long long)p->et_detach_prefix_toks, (unsigned long long)p->et_detach_copied_toks);
    fprintf(f, "hdr_dir replay_calls=%llu replay_toks=%llu cont_calls=%llu cont_toks=%llu dir_calls=%llu if_eval_cold=%llu inc_impl=%llu\n",
            (unsigned long long)p->hdr_replay_calls, (unsigned long long)p->hdr_replay_toks_out,
            (unsigned long long)p->hdr_cont_calls, (unsigned long long)p->hdr_cont_toks_out,
            (unsigned long long)p->dir_calls, (unsigned long long)p->if_eval_cold_calls, (unsigned long long)p->inc_impl_calls);
    fprintf(f, "carry lower_ev=%llu lower_toks=%llu defer_ev=%llu defer_toks=%llu tile_grow=%llu\n",
            (unsigned long long)p->carry_lower_events, (unsigned long long)p->carry_lower_toks,
            (unsigned long long)p->carry_defer_events, (unsigned long long)p->carry_defer_toks,
            (unsigned long long)p->tile_grow_events);
    fprintf(f, "V35B_END\n");
    
}

#endif
