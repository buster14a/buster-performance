// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Measurement-only probe header for #5272 & #5273 (header-segment validation, replay, baking, and teardown).
// Zero behavioral changes to Wavefront Engine; all state lives outside WfEngine.
#ifndef PROBE_HDR_REPLAY_H
#define PROBE_HDR_REPLAY_H

#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>

typedef struct ProbeHdrClock ProbeHdrClock;
struct ProbeHdrClock
{
    int fd;
    struct perf_event_mmap_page* pc;
    bool use_rdpmc;
    uint64_t t0_cyc;
    uint64_t t0_tsc;
};

static ProbeHdrClock g_hc_clk = { .fd = -1, .pc = NULL, .use_rdpmc = false };

static inline uint64_t probe_h_rdtscp(void)
{
    uint32_t lo = 0u, hi = 0u, aux = 0u;
    __asm__ volatile("lfence\n\trdtscp" : "=a"(lo), "=d"(hi), "=c"(aux) :: "memory");
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}

static inline uint64_t probe_h_rdpmc(uint32_t idx)
{
    uint32_t lo = 0u, hi = 0u;
    __asm__ volatile("lfence\n\trdpmc" : "=a"(lo), "=d"(hi) : "c"(idx) : "memory");
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}

static inline uint64_t probe_h_cycles(void)
{
    if (__builtin_expect(g_hc_clk.use_rdpmc, 1))
    {
        struct perf_event_mmap_page* const pc = g_hc_clk.pc;
        uint32_t seq;
        uint64_t val = 0u;
        do
        {
            seq = __atomic_load_n(&pc->lock, __ATOMIC_ACQUIRE);
            const uint32_t idx = pc->index;
            const int64_t off = pc->offset;
            const uint32_t width = pc->pmc_width;
            if (idx != 0u)
            {
                uint64_t pmc = probe_h_rdpmc(idx - 1u);
                pmc = (uint64_t)((int64_t)(pmc << (64u - width)) >> (64u - width));
                val = (uint64_t)(off + (int64_t)pmc);
            }
            else
            {
                val = (uint64_t)off;
            }
        } while (__atomic_load_n(&pc->lock, __ATOMIC_ACQUIRE) != seq || (seq & 1u) != 0u);
        return val;
    }
    return probe_h_rdtscp();
}

static void probe_h_clock_init(void)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = PERF_TYPE_HARDWARE;
    attr.size = sizeof(attr);
    attr.config = PERF_COUNT_HW_CPU_CYCLES;
    attr.exclude_kernel = 1;
    attr.exclude_hv = 1;
    const int fd = (int)wf_sys_call6(SYS_perf_event_open, (long)&attr, 0, -1, -1, 0, 0);
    if (fd >= 0)
    {
        void* const m = wf_sys_mmap(NULL, 4096u, PROT_READ, MAP_SHARED, fd, 0);
        if (m != MAP_FAILED)
        {
            struct perf_event_mmap_page* const pc = (struct perf_event_mmap_page*)m;
            if (pc->cap_user_rdpmc && pc->index != 0u)
            {
                g_hc_clk.fd = fd;
                g_hc_clk.pc = pc;
                g_hc_clk.use_rdpmc = true;
            }
            else
            {
                (void)wf_sys_munmap(m, 4096u);
                (void)wf_sys_close(fd);
            }
        }
        else
        {
            (void)wf_sys_close(fd);
        }
    }
    g_hc_clk.t0_cyc = probe_h_cycles();
    g_hc_clk.t0_tsc = probe_h_rdtscp();
}

typedef struct ProbeSegStats ProbeSegStats;
struct ProbeSegStats
{
    uint64_t calls;
    uint64_t fast_id_true;
    uint64_t fast_id_false;
    uint64_t passed;
    uint64_t failed_kw;
    uint64_t failed_dep_k0;
    uint64_t failed_dep_k1;
    uint64_t failed_dep_k2;
    uint64_t failed_sym_mnbm;
    uint64_t sum_dep_total;
    uint64_t sum_dep_k0;
    uint64_t sum_dep_k1;
    uint64_t sum_dep_k2;
    uint64_t sum_dep_checked;
    uint64_t sum_sym_total;
    uint64_t sum_sym_mnbm;
    uint64_t sum_distinct_sym_words;
    uint64_t sum_distinct_dep02_words;
    uint64_t sum_distinct_dep_all_words;
    uint64_t sum_distinct_sym_words_when_checked;
    uint64_t sum_sym_mnbm_when_checked;
    uint64_t sym_loop_reached;
    uint64_t cycles;
    uint64_t fail_dep_idx_hist[18]; // 0..15 exact, 16 = 16..31, 17 = 32+
};

typedef struct ProbeHdrState ProbeHdrState;
struct ProbeHdrState
{
    bool enabled;
    const char* out_dir;
    FILE* f_seg_ok;
    FILE* f_try_seg0;
    FILE* f_bakes;

    // #5273: wf_hdr_seg_ok_cold (seg >= 1) and wf_hdr_try_match_cold (seg 0)
    ProbeSegStats seg_ok;
    ProbeSegStats try_seg0;

    uint64_t try_match_calls;
    uint64_t try_match_hits;
    uint64_t try_match_misses;
    uint64_t try_match_cycles;
    uint64_t try_vars_checked_hist[6]; // 0, 1, 2, 3, 4, 5+

    // wf_cond_hdr_try_cold
    uint64_t cond_calls;
    uint64_t cond_hits;
    uint64_t cond_cycles;

    // #5272: wf_hdr_replay_seg_cold
    uint64_t replay_calls;
    uint64_t replay_cycles;
    uint64_t replay_cnt0;
    uint64_t replay_fast_empty1;
    uint64_t replay_baked_calls;
    uint64_t replay_baked_ov_fallback;
    uint64_t replay_slow_calls;
    uint64_t replay_sum_cnt;
    uint64_t replay_sum_nbw;
    uint64_t replay_sum_nbl;
    uint64_t replay_any_ov_cnt;
    uint64_t replay_any_low_cnt;
    uint64_t replay_has_pdep_cnt;
    uint64_t replay_inv_checked;
    uint64_t replay_inv_agree;
    uint64_t replay_inv_mismatch;
    uint64_t replay_inv_mismatch_moi1_imb0;
    uint64_t replay_inv_mismatch_moi0_imb1;
    uint64_t replay_contig_full_calls;
    uint64_t replay_contig_full_macs;
    uint64_t replay_sum_runs;
    uint64_t replay_macs_in_run4;
    uint64_t replay_macs_in_run8;
    uint64_t replay_sum_slow_macs;

    // #5272: wf_hdr_bake_mac_seg_cold
    uint64_t bake_calls;
    uint64_t bake_ok;
    uint64_t bake_abort;
    uint64_t bake_cycles;
    uint64_t bake_sum_cnt;
    uint64_t bake_sum_nbw;
    uint64_t bake_sum_nbl;
    uint64_t bake_sum_j; // exact O(N^2) linear scan inner iterations
    uint64_t bake_max_cnt;
    uint64_t bake_max_nbw;
    uint64_t bake_max_j;
    uint64_t bake_contig_full;

    // #5272: wf_engine_reset_warm macro teardown
    uint64_t reset_calls;
    uint64_t reset_persist_calls;
    uint64_t reset_cycles;
    uint64_t reset_mac_loop_cycles;
    uint64_t reset_mac_iters_total;
    uint64_t reset_mac_iters_above_pre;
    uint64_t reset_mac_need_imv_calls;
    uint64_t reset_bit_words_bytes_sum;

    uint32_t cur_unit_idx;
};

static ProbeHdrState g_ph;

static void probe_h_init(void)
{
    memset(&g_ph, 0, sizeof(g_ph));
    probe_h_clock_init();
    const char* const dir = getenv("PROBE_HDR_DIR");
    if (dir != NULL && dir[0] != '\0')
    {
        g_ph.enabled = true;
        g_ph.out_dir = dir;
        char p[512];
        snprintf(p, sizeof(p), "%s/seg_ok_events.tsv", dir);
        g_ph.f_seg_ok = fopen(p, "wb");
        if (g_ph.f_seg_ok != NULL)
        {
            fprintf(g_ph.f_seg_ok,
                    "unit_idx\tseg\tfast_id\tdep_total\tdep_k0\tdep_k1\tdep_k2\tdep_checked\t"
                    "sym_total\tsym_mnbm\tdistinct_sym_w\tdistinct_dep02_w\tdistinct_dep_all_w\t"
                    "passed\tfail_stage\tfail_dep_idx\tcycles\n");
        }
        snprintf(p, sizeof(p), "%s/try_seg0_events.tsv", dir);
        g_ph.f_try_seg0 = fopen(p, "wb");
        if (g_ph.f_try_seg0 != NULL)
        {
            fprintf(g_ph.f_try_seg0,
                    "unit_idx\tvar_idx\tfast_id\tdep_total\tdep_k0\tdep_k1\tdep_k2\tdep_checked\t"
                    "sym_total\tsym_mnbm\tdistinct_sym_w\tdistinct_dep02_w\tdistinct_dep_all_w\t"
                    "passed\tfail_stage\tfail_dep_idx\tcycles\n");
        }
        snprintf(p, sizeof(p), "%s/bake_events.tsv", dir);
        g_ph.f_bakes = fopen(p, "wb");
        if (g_ph.f_bakes != NULL)
        {
            fprintf(g_ph.f_bakes,
                    "unit_idx\tcnt\tnbw\tnbl\tsum_j\tok\tcontig_full\tn_runs\tcycles\n");
        }
    }
}

static uint32_t probe_h_count_distinct_words_u32(const uint32_t* ids, uint32_t n)
{
    uint64_t seen[BUSTER_WF_MAX_IDENTS / 64u / 64u + 2u];
    uint32_t distinct = 0u;
    if (n == 0u)
    {
        return 0u;
    }
    memset(seen, 0, sizeof(seen));
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t w = ids[i] >> 6;
        const uint32_t sw = w >> 6;
        const uint64_t sb = UINT64_C(1) << (w & 63u);
        if (sw < (uint32_t)(sizeof(seen) / sizeof(seen[0])) && (seen[sw] & sb) == 0u)
        {
            seen[sw] |= sb;
            distinct += 1u;
        }
    }
    return distinct;
}

static void probe_h_record_seg(
    ProbeSegStats* st, FILE* logf, uint32_t seg_or_var, bool fast_id,
    const WfHdrReplayPool* pool, const WfHdrVariant* v,
    uint32_t dep_a, uint32_t dep_b, uint32_t sym_a, uint32_t sym_b,
    bool passed, const char* fail_stage, int32_t fail_dep_idx, uint32_t dep_checked,
    bool sym_reached, uint64_t cyc)
{
    st->calls += 1u;
    st->cycles += cyc;
    if (fast_id)
    {
        st->fast_id_true += 1u;
    }
    else
    {
        st->fast_id_false += 1u;
    }
    if (passed)
    {
        st->passed += 1u;
    }
    else if (strcmp(fail_stage, "kw_mask") == 0)
    {
        st->failed_kw += 1u;
    }
    else if (strcmp(fail_stage, "dep_k0") == 0)
    {
        st->failed_dep_k0 += 1u;
    }
    else if (strcmp(fail_stage, "dep_k1") == 0)
    {
        st->failed_dep_k1 += 1u;
    }
    else if (strcmp(fail_stage, "dep_k2") == 0)
    {
        st->failed_dep_k2 += 1u;
    }
    else if (strcmp(fail_stage, "sym_mnbm") == 0)
    {
        st->failed_sym_mnbm += 1u;
    }
    if (fail_dep_idx >= 0)
    {
        const uint32_t b = fail_dep_idx < 16 ? (uint32_t)fail_dep_idx : (fail_dep_idx < 32 ? 16u : 17u);
        st->fail_dep_idx_hist[b] += 1u;
    }

    uint32_t dep_k0 = 0u, dep_k1 = 0u, dep_k2 = 0u;
    uint32_t dep02_ids[2048];
    uint32_t dep_all_ids[2048];
    uint32_t n02 = 0u, nall = 0u;
    const uint32_t dep_total = dep_b - dep_a;
    for (uint32_t di = dep_a; di < dep_b; di += 1u)
    {
        const WfHdrDep* const d = &pool->deps[v->dep_start + di];
        if (d->kind == 0u)
        {
            dep_k0 += 1u;
            if (d->batch_id != 0u && n02 < 2048u)
            {
                dep02_ids[n02++] = d->batch_id;
            }
        }
        else if (d->kind == 1u)
        {
            dep_k1 += 1u;
        }
        else
        {
            dep_k2 += 1u;
            if (d->batch_id != 0u && n02 < 2048u)
            {
                dep02_ids[n02++] = d->batch_id;
            }
        }
        if (d->batch_id != 0u && nall < 2048u)
        {
            dep_all_ids[nall++] = d->batch_id;
        }
    }

    uint32_t sym_mnbm = 0u;
    uint32_t sym_ids[4096];
    uint32_t nsym_ids = 0u;
    const uint32_t sym_total = sym_b - sym_a;
    for (uint32_t si = sym_a; si < sym_b; si += 1u)
    {
        const WfHdrSym* const sy = &pool->syms[v->sym_start + si];
        if (sy->must_not_be_macro != 0u)
        {
            sym_mnbm += 1u;
            if (sy->batch_id != 0u && nsym_ids < 4096u)
            {
                sym_ids[nsym_ids++] = sy->batch_id;
            }
        }
    }

    const uint32_t dw_sym = probe_h_count_distinct_words_u32(sym_ids, nsym_ids);
    const uint32_t dw_dep02 = probe_h_count_distinct_words_u32(dep02_ids, n02);
    const uint32_t dw_dep_all = probe_h_count_distinct_words_u32(dep_all_ids, nall);

    st->sum_dep_total += dep_total;
    st->sum_dep_k0 += dep_k0;
    st->sum_dep_k1 += dep_k1;
    st->sum_dep_k2 += dep_k2;
    st->sum_dep_checked += dep_checked;
    st->sum_sym_total += sym_total;
    st->sum_sym_mnbm += sym_mnbm;
    st->sum_distinct_sym_words += dw_sym;
    st->sum_distinct_dep02_words += dw_dep02;
    st->sum_distinct_dep_all_words += dw_dep_all;
    if (sym_reached)
    {
        st->sym_loop_reached += 1u;
        st->sum_sym_mnbm_when_checked += sym_mnbm;
        st->sum_distinct_sym_words_when_checked += dw_sym;
    }

    if (logf != NULL)
    {
        fprintf(logf, "%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%s\t%d\t%llu\n",
                g_ph.cur_unit_idx, seg_or_var, fast_id ? 1u : 0u,
                dep_total, dep_k0, dep_k1, dep_k2, dep_checked,
                sym_total, sym_mnbm, dw_sym, dw_dep02, dw_dep_all,
                passed ? 1u : 0u, fail_stage, (int)fail_dep_idx, (unsigned long long)cyc);
    }
}

static void probe_h_check_runs(const uint32_t* ids, uint32_t cnt, bool* out_full, uint32_t* out_runs,
                               uint32_t* out_in_run4, uint32_t* out_in_run8)
{
    uint32_t runs = 0u, r4 = 0u, r8 = 0u;
    uint32_t i = 0u;
    while (i < cnt)
    {
        uint32_t j = i + 1u;
        while (j < cnt && ids[j] == ids[j - 1u] + 1u)
        {
            j += 1u;
        }
        const uint32_t len = j - i;
        runs += 1u;
        if (len >= 4u)
        {
            r4 += len;
        }
        if (len >= 8u)
        {
            r8 += len;
        }
        i = j;
    }
    *out_full = (cnt > 0u && runs == 1u);
    *out_runs = runs;
    *out_in_run4 = r4;
    *out_in_run8 = r8;
}

static void probe_h_dump_summary(const WfEngine* eng)
{
    if (!g_ph.enabled)
    {
        return;
    }
    const uint64_t t1_cyc = probe_h_cycles();
    const uint64_t t1_tsc = probe_h_rdtscp();
    const uint64_t tot_cyc = t1_cyc - g_hc_clk.t0_cyc;
    const uint64_t tot_tsc = t1_tsc - g_hc_clk.t0_tsc;

    // Count multi-variant headers in hdr_pool->ino_ht
    uint64_t hdr_var_hist[8] = { 0 };
    uint64_t total_hdrs = 0u, total_vars = 0u;
    if (eng->hdr_pool != NULL)
    {
        const WfHdrReplayPool* const pool = eng->hdr_pool;
        total_vars = pool->var_count;
        for (uint32_t i = 0u; i < BUSTER_WF_HR_INO_HT; i += 1u)
        {
            const WfHdrInoSlot* const s = &pool->ino_ht[i];
            if (s->dev != 0u || s->ino != 0u)
            {
                uint32_t nv = 0u;
                uint16_t cur = s->head_var;
                while (cur != 0u)
                {
                    nv += 1u;
                    cur = pool->vars[cur - 1u].next_var;
                }
                total_hdrs += 1u;
                hdr_var_hist[nv < 7u ? nv : 7u] += 1u;
            }
        }
    }

    char p[512];
    snprintf(p, sizeof(p), "%s/hdr_replay_summary.tsv", g_ph.out_dir);
    FILE* const f = fopen(p, "wb");
    if (f != NULL)
    {
        fprintf(f, "metric\tvalue\n");
        fprintf(f, "clock_mode\t%s\n", g_hc_clk.use_rdpmc ? "rdpmc_cycles_u" : "rdtscp_ticks");
        fprintf(f, "total_proc_cycles\t%llu\n", (unsigned long long)tot_cyc);
        fprintf(f, "total_proc_tsc\t%llu\n", (unsigned long long)tot_tsc);
        fprintf(f, "hdr_pool_unique_headers\t%llu\n", (unsigned long long)total_hdrs);
        fprintf(f, "hdr_pool_total_variants\t%llu\n", (unsigned long long)total_vars);
        for (uint32_t k = 1u; k <= 5u; k += 1u)
        {
            fprintf(f, "hdr_pool_headers_with_%u_vars\t%llu\n", k, (unsigned long long)hdr_var_hist[k]);
        }

        const ProbeSegStats* arr[2] = { &g_ph.seg_ok, &g_ph.try_seg0 };
        const char* names[2] = { "seg_ok", "try_seg0" };
        for (uint32_t ai = 0u; ai < 2u; ai += 1u)
        {
            const ProbeSegStats* const s = arr[ai];
            const char* const nm = names[ai];
            fprintf(f, "%s_calls\t%llu\n", nm, (unsigned long long)s->calls);
            fprintf(f, "%s_cycles\t%llu\n", nm, (unsigned long long)s->cycles);
            fprintf(f, "%s_fast_id_true\t%llu\n", nm, (unsigned long long)s->fast_id_true);
            fprintf(f, "%s_fast_id_false\t%llu\n", nm, (unsigned long long)s->fast_id_false);
            fprintf(f, "%s_passed\t%llu\n", nm, (unsigned long long)s->passed);
            fprintf(f, "%s_failed_kw\t%llu\n", nm, (unsigned long long)s->failed_kw);
            fprintf(f, "%s_failed_dep_k0\t%llu\n", nm, (unsigned long long)s->failed_dep_k0);
            fprintf(f, "%s_failed_dep_k1\t%llu\n", nm, (unsigned long long)s->failed_dep_k1);
            fprintf(f, "%s_failed_dep_k2\t%llu\n", nm, (unsigned long long)s->failed_dep_k2);
            fprintf(f, "%s_failed_sym_mnbm\t%llu\n", nm, (unsigned long long)s->failed_sym_mnbm);
            fprintf(f, "%s_sum_dep_total\t%llu\n", nm, (unsigned long long)s->sum_dep_total);
            fprintf(f, "%s_sum_dep_k0\t%llu\n", nm, (unsigned long long)s->sum_dep_k0);
            fprintf(f, "%s_sum_dep_k1\t%llu\n", nm, (unsigned long long)s->sum_dep_k1);
            fprintf(f, "%s_sum_dep_k2\t%llu\n", nm, (unsigned long long)s->sum_dep_k2);
            fprintf(f, "%s_sum_dep_checked\t%llu\n", nm, (unsigned long long)s->sum_dep_checked);
            fprintf(f, "%s_sum_sym_total\t%llu\n", nm, (unsigned long long)s->sum_sym_total);
            fprintf(f, "%s_sum_sym_mnbm\t%llu\n", nm, (unsigned long long)s->sum_sym_mnbm);
            fprintf(f, "%s_sum_distinct_sym_words\t%llu\n", nm, (unsigned long long)s->sum_distinct_sym_words);
            fprintf(f, "%s_sum_distinct_dep02_words\t%llu\n", nm, (unsigned long long)s->sum_distinct_dep02_words);
            fprintf(f, "%s_sum_distinct_dep_all_words\t%llu\n", nm, (unsigned long long)s->sum_distinct_dep_all_words);
            fprintf(f, "%s_sym_loop_reached\t%llu\n", nm, (unsigned long long)s->sym_loop_reached);
            fprintf(f, "%s_sum_sym_mnbm_when_checked\t%llu\n", nm, (unsigned long long)s->sum_sym_mnbm_when_checked);
            fprintf(f, "%s_sum_distinct_sym_words_when_checked\t%llu\n", nm, (unsigned long long)s->sum_distinct_sym_words_when_checked);
            for (uint32_t hi = 0u; hi < 18u; hi += 1u)
            {
                fprintf(f, "%s_fail_dep_idx_%u\t%llu\n", nm, hi, (unsigned long long)s->fail_dep_idx_hist[hi]);
            }
        }

        fprintf(f, "try_match_calls\t%llu\n", (unsigned long long)g_ph.try_match_calls);
        fprintf(f, "try_match_hits\t%llu\n", (unsigned long long)g_ph.try_match_hits);
        fprintf(f, "try_match_misses\t%llu\n", (unsigned long long)g_ph.try_match_misses);
        fprintf(f, "try_match_cycles\t%llu\n", (unsigned long long)g_ph.try_match_cycles);
        for (uint32_t k = 0u; k < 6u; k += 1u)
        {
            fprintf(f, "try_vars_checked_%u\t%llu\n", k, (unsigned long long)g_ph.try_vars_checked_hist[k]);
        }

        fprintf(f, "cond_calls\t%llu\n", (unsigned long long)g_ph.cond_calls);
        fprintf(f, "cond_hits\t%llu\n", (unsigned long long)g_ph.cond_hits);
        fprintf(f, "cond_cycles\t%llu\n", (unsigned long long)g_ph.cond_cycles);

        fprintf(f, "replay_calls\t%llu\n", (unsigned long long)g_ph.replay_calls);
        fprintf(f, "replay_cycles\t%llu\n", (unsigned long long)g_ph.replay_cycles);
        fprintf(f, "replay_cnt0\t%llu\n", (unsigned long long)g_ph.replay_cnt0);
        fprintf(f, "replay_fast_empty1\t%llu\n", (unsigned long long)g_ph.replay_fast_empty1);
        fprintf(f, "replay_baked_calls\t%llu\n", (unsigned long long)g_ph.replay_baked_calls);
        fprintf(f, "replay_baked_ov_fallback\t%llu\n", (unsigned long long)g_ph.replay_baked_ov_fallback);
        fprintf(f, "replay_slow_calls\t%llu\n", (unsigned long long)g_ph.replay_slow_calls);
        fprintf(f, "replay_sum_cnt\t%llu\n", (unsigned long long)g_ph.replay_sum_cnt);
        fprintf(f, "replay_sum_nbw\t%llu\n", (unsigned long long)g_ph.replay_sum_nbw);
        fprintf(f, "replay_sum_nbl\t%llu\n", (unsigned long long)g_ph.replay_sum_nbl);
        fprintf(f, "replay_any_ov_cnt\t%llu\n", (unsigned long long)g_ph.replay_any_ov_cnt);
        fprintf(f, "replay_any_low_cnt\t%llu\n", (unsigned long long)g_ph.replay_any_low_cnt);
        fprintf(f, "replay_has_pdep_cnt\t%llu\n", (unsigned long long)g_ph.replay_has_pdep_cnt);
        fprintf(f, "replay_inv_checked\t%llu\n", (unsigned long long)g_ph.replay_inv_checked);
        fprintf(f, "replay_inv_agree\t%llu\n", (unsigned long long)g_ph.replay_inv_agree);
        fprintf(f, "replay_inv_mismatch\t%llu\n", (unsigned long long)g_ph.replay_inv_mismatch);
        fprintf(f, "replay_inv_mismatch_moi1_imb0\t%llu\n", (unsigned long long)g_ph.replay_inv_mismatch_moi1_imb0);
        fprintf(f, "replay_inv_mismatch_moi0_imb1\t%llu\n", (unsigned long long)g_ph.replay_inv_mismatch_moi0_imb1);
        fprintf(f, "replay_contig_full_calls\t%llu\n", (unsigned long long)g_ph.replay_contig_full_calls);
        fprintf(f, "replay_contig_full_macs\t%llu\n", (unsigned long long)g_ph.replay_contig_full_macs);
        fprintf(f, "replay_sum_runs\t%llu\n", (unsigned long long)g_ph.replay_sum_runs);
        fprintf(f, "replay_macs_in_run4\t%llu\n", (unsigned long long)g_ph.replay_macs_in_run4);
        fprintf(f, "replay_macs_in_run8\t%llu\n", (unsigned long long)g_ph.replay_macs_in_run8);
        fprintf(f, "replay_sum_slow_macs\t%llu\n", (unsigned long long)g_ph.replay_sum_slow_macs);

        fprintf(f, "bake_calls\t%llu\n", (unsigned long long)g_ph.bake_calls);
        fprintf(f, "bake_ok\t%llu\n", (unsigned long long)g_ph.bake_ok);
        fprintf(f, "bake_abort\t%llu\n", (unsigned long long)g_ph.bake_abort);
        fprintf(f, "bake_cycles\t%llu\n", (unsigned long long)g_ph.bake_cycles);
        fprintf(f, "bake_sum_cnt\t%llu\n", (unsigned long long)g_ph.bake_sum_cnt);
        fprintf(f, "bake_sum_nbw\t%llu\n", (unsigned long long)g_ph.bake_sum_nbw);
        fprintf(f, "bake_sum_nbl\t%llu\n", (unsigned long long)g_ph.bake_sum_nbl);
        fprintf(f, "bake_sum_j\t%llu\n", (unsigned long long)g_ph.bake_sum_j);
        fprintf(f, "bake_max_cnt\t%llu\n", (unsigned long long)g_ph.bake_max_cnt);
        fprintf(f, "bake_max_nbw\t%llu\n", (unsigned long long)g_ph.bake_max_nbw);
        fprintf(f, "bake_max_j\t%llu\n", (unsigned long long)g_ph.bake_max_j);
        fprintf(f, "bake_contig_full\t%llu\n", (unsigned long long)g_ph.bake_contig_full);

        fprintf(f, "reset_calls\t%llu\n", (unsigned long long)g_ph.reset_calls);
        fprintf(f, "reset_persist_calls\t%llu\n", (unsigned long long)g_ph.reset_persist_calls);
        fprintf(f, "reset_cycles\t%llu\n", (unsigned long long)g_ph.reset_cycles);
        fprintf(f, "reset_mac_loop_cycles\t%llu\n", (unsigned long long)g_ph.reset_mac_loop_cycles);
        fprintf(f, "reset_mac_iters_total\t%llu\n", (unsigned long long)g_ph.reset_mac_iters_total);
        fprintf(f, "reset_mac_iters_above_pre\t%llu\n", (unsigned long long)g_ph.reset_mac_iters_above_pre);
        fprintf(f, "reset_mac_need_imv_calls\t%llu\n", (unsigned long long)g_ph.reset_mac_need_imv_calls);
        fprintf(f, "reset_bit_words_bytes_sum\t%llu\n", (unsigned long long)g_ph.reset_bit_words_bytes_sum);
        fclose(f);
    }
    if (g_ph.f_seg_ok != NULL) { fclose(g_ph.f_seg_ok); g_ph.f_seg_ok = NULL; }
    if (g_ph.f_try_seg0 != NULL) { fclose(g_ph.f_try_seg0); g_ph.f_try_seg0 = NULL; }
    if (g_ph.f_bakes != NULL) { fclose(g_ph.f_bakes); g_ph.f_bakes = NULL; }
}

#endif
