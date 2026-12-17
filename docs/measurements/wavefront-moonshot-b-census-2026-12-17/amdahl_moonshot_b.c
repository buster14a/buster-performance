// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Moonshot B (8-Core Single-File Wavefront) Unified Amdahl Ceiling Calculator.
// Inputs: exact measured Ryzen 7 9700X (benchpress, CPU 2, sibling CPU 10 offline)
//         receipts from stock main (bbaa943b), Sub-Census 1A (#5306),
//         Sub-Census 1B (#5265), and Sub-Census 1C (#5231).

#include <math.h>
#include <stdint.h>
#include <stdio.h>

typedef struct WfWorkloadData
{
    const char* name;
    // Stock warm --perf-stages (M cycles, 5-rep mean, running=100.00%)
    double warm_ms;
    double warm_uninstr_m;
    double stg_read;
    double stg_lex;
    double stg_intern;
    double stg_pp;
    double stg_struct;
    double stg_file_scope;
    double stg_func_body;
    double stg_encode;
    double stg_elf_write;
    // Stock cold fresh-process wf_bench (7-rep wall med, 5-rep perf med, running=100.00%)
    double cold_ms;
    double cold_cyc_u;
    double cold_cyc_k;
    uint32_t cold_flt;
    // Sub-Census 1A (#5306): deferred job schedule speedups (0.0 if non-unity / eager)
    uint32_t def_jobs;
    double def_sum_tsc_m; // M TSC ticks (3.800 GHz invariant TSC)
    double sp_def_prefix_8w;
    double sp_def_jobend_8w;
    double sp_def_callsite_8w;
    double sp_def_oracle_8w;
    double sp_def_callsite_16w;
    // Sub-Census 1B (#5265): --wf-directives-only measured 9700X costs
    double dir_total_mb;
    double dir_active_mb;
    double dir_fast128_mb;
    double dir_warm_ms;
    double dir_warm_cyc_u;
    double dir_warm_cyc_k;
    double dir_cold_ms;
    double dir_cold_cyc_u;
    double dir_cold_cyc_k;
    uint32_t dir_cold_flt;
    // Sub-Census 1C (#5231): T1M lookups & frozen-snapshot outer-tile replay (d=4, d=8)
    uint64_t t1m_lookups;
    uint64_t t1m_out_d4_unres;
    uint64_t t1m_out_d4_distinct;
    uint64_t t1m_out_d4_dedup_bytes;
    uint64_t t1m_out_d8_unres;
    uint64_t t1m_out_d8_distinct;
    uint64_t t1m_out_d8_dedup_bytes;
} WfWorkloadData;

static const WfWorkloadData k_workloads[4] = {
    {
        .name = "sqlite3",
        .warm_ms = 8.200,
        .warm_uninstr_m = 43.383,
        .stg_read = 0.081,
        .stg_lex = 9.846,
        .stg_intern = 3.739,
        .stg_pp = 5.055,
        .stg_struct = 0.324,
        .stg_file_scope = 1.822,
        .stg_func_body = 20.881,
        .stg_encode = 1.595,
        .stg_elf_write = 0.210,
        .cold_ms = 8.570,
        .cold_cyc_u = 43.72,
        .cold_cyc_k = 3.20,
        .cold_flt = 348u,
        .def_jobs = 1u,
        .def_sum_tsc_m = 0.0,
        .sp_def_prefix_8w = 1.000,
        .sp_def_jobend_8w = 1.000,
        .sp_def_callsite_8w = 1.000,
        .sp_def_oracle_8w = 8.000,
        .sp_def_callsite_16w = 1.000,
        .dir_total_mb = (6401171.0 + 3596262.0) / 1e6,
        .dir_active_mb = 6401171.0 / 1e6,
        .dir_fast128_mb = 2044416.0 / 1e6,
        .dir_warm_ms = 2.338,
        .dir_warm_cyc_u = 12.205,
        .dir_warm_cyc_k = 0.754,
        .dir_cold_ms = 2.798,
        .dir_cold_cyc_u = 12.69,
        .dir_cold_cyc_k = 2.51,
        .dir_cold_flt = 263u,
        .t1m_lookups = 55014u,
        .t1m_out_d4_unres = 31287u,
        .t1m_out_d4_distinct = 7633u,
        .t1m_out_d4_dedup_bytes = 269804u,
        .t1m_out_d8_unres = 41681u,
        .t1m_out_d8_distinct = 10163u,
        .t1m_out_d8_dedup_bytes = 360227u,
    },
    {
        .name = "raddbg",
        .warm_ms = 29.115,
        .warm_uninstr_m = 156.094,
        .stg_read = 0.001,
        .stg_lex = 25.732,
        .stg_intern = 20.492,
        .stg_pp = 22.293,
        .stg_struct = 2.126,
        .stg_file_scope = 16.920,
        .stg_func_body = 59.751,
        .stg_encode = 4.805,
        .stg_elf_write = 1.296,
        .cold_ms = 34.573,
        .cold_cyc_u = 161.22,
        .cold_cyc_k = 24.92,
        .cold_flt = 1384u,
        .def_jobs = 2324u,
        .def_sum_tsc_m = 43.116168,
        .sp_def_prefix_8w = 2.146,
        .sp_def_jobend_8w = 3.624,
        .sp_def_callsite_8w = 4.528,
        .sp_def_oracle_8w = 7.979,
        .sp_def_callsite_16w = 5.345,
        .dir_total_mb = (29195560.0 + 1980235.0) / 1e6,
        .dir_active_mb = 29195560.0 / 1e6,
        .dir_fast128_mb = 23267136.0 / 1e6,
        .dir_warm_ms = 5.691,
        .dir_warm_cyc_u = 31.316,
        .dir_warm_cyc_k = 0.173,
        .dir_cold_ms = 8.737,
        .dir_cold_cyc_u = 33.42,
        .dir_cold_cyc_k = 11.85,
        .dir_cold_flt = 775u,
        .t1m_lookups = 635414u,
        .t1m_out_d4_unres = 237164u,
        .t1m_out_d4_distinct = 29693u,
        .t1m_out_d4_dedup_bytes = 1550577u,
        .t1m_out_d8_unres = 357473u,
        .t1m_out_d8_distinct = 30841u,
        .t1m_out_d8_dedup_bytes = 2053283u,
    },
    {
        .name = "radbin",
        .warm_ms = 8.052,
        .warm_uninstr_m = 43.668,
        .stg_read = 0.001,
        .stg_lex = 9.211,
        .stg_intern = 5.687,
        .stg_pp = 9.859,
        .stg_struct = 0.454,
        .stg_file_scope = 3.250,
        .stg_func_body = 13.969,
        .stg_encode = 1.033,
        .stg_elf_write = 0.107,
        .cold_ms = 9.745,
        .cold_cyc_u = 43.81,
        .cold_cyc_k = 8.59,
        .cold_flt = 386u,
        .def_jobs = 615u,
        .def_sum_tsc_m = 9.729672,
        .sp_def_prefix_8w = 2.627,
        .sp_def_jobend_8w = 4.965,
        .sp_def_callsite_8w = 6.029,
        .sp_def_oracle_8w = 7.939,
        .sp_def_callsite_16w = 6.774,
        .dir_total_mb = (5248054.0 + 1210456.0) / 1e6,
        .dir_active_mb = 5248054.0 / 1e6,
        .dir_fast128_mb = 2770304.0 / 1e6,
        .dir_warm_ms = 2.426,
        .dir_warm_cyc_u = 13.387,
        .dir_warm_cyc_k = 0.054,
        .dir_cold_ms = 3.633,
        .dir_cold_cyc_u = 14.69,
        .dir_cold_cyc_k = 5.62,
        .dir_cold_flt = 269u,
        .t1m_lookups = 68129u,
        .t1m_out_d4_unres = 40536u,
        .t1m_out_d4_distinct = 14553u,
        .t1m_out_d4_dedup_bytes = 457620u,
        .t1m_out_d8_unres = 52869u,
        .t1m_out_d8_distinct = 17776u,
        .t1m_out_d8_dedup_bytes = 572577u,
    },
    {
        .name = "lnk",
        .warm_ms = 10.392,
        .warm_uninstr_m = 56.690,
        .stg_read = 0.004,
        .stg_lex = 9.904,
        .stg_intern = 6.392,
        .stg_pp = 10.172,
        .stg_struct = 0.518,
        .stg_file_scope = 3.866,
        .stg_func_body = 23.138,
        .stg_encode = 1.617,
        .stg_elf_write = 0.191,
        .cold_ms = 12.221,
        .cold_cyc_u = 56.77,
        .cold_cyc_k = 9.38,
        .cold_flt = 405u,
        .def_jobs = 1644u,
        .def_sum_tsc_m = 16.263012,
        .sp_def_prefix_8w = 3.023,
        .sp_def_jobend_8w = 7.905,
        .sp_def_callsite_8w = 7.790,
        .sp_def_oracle_8w = 7.975,
        .sp_def_callsite_16w = 10.735,
        .dir_total_mb = (6151491.0 + 1221359.0) / 1e6,
        .dir_active_mb = 6151491.0 / 1e6,
        .dir_fast128_mb = 3513728.0 / 1e6,
        .dir_warm_ms = 2.557,
        .dir_warm_cyc_u = 14.048,
        .dir_warm_cyc_k = 0.117,
        .dir_cold_ms = 3.921,
        .dir_cold_cyc_u = 15.73,
        .dir_cold_cyc_k = 6.09,
        .dir_cold_flt = 285u,
        .t1m_lookups = 90129u,
        .t1m_out_d4_unres = 59878u,
        .t1m_out_d4_distinct = 18819u,
        .t1m_out_d4_dedup_bytes = 618169u,
        .t1m_out_d8_unres = 73249u,
        .t1m_out_d8_distinct = 22444u,
        .t1m_out_d8_dedup_bytes = 744690u,
    },
};

static double sum_stages(const WfWorkloadData* w)
{
    return w->stg_read + w->stg_lex + w->stg_intern + w->stg_pp + w->stg_struct +
           w->stg_file_scope + w->stg_func_body + w->stg_encode + w->stg_elf_write;
}

int main(void)
{
    printf("=== 1. Sub-Census 1A (#5306): Deferred-Only Full-Compile E2E Amdahl (8W) ===\n");
    printf("%-8s  %-6s  %7s  %7s  %7s  %7s  %7s  %7s  %7s\n",
           "corpus", "basis", "def_%", "nondef%", "pfx8", "end8", "cs8", "orc8", "cs/end");
    for (int i = 1; i < 4; i += 1)
    {
        const WfWorkloadData* w = &k_workloads[i];
        const double st = sum_stages(w);
        const double ct = w->cold_cyc_u + w->cold_cyc_k;

        // Basis A: Warm FUNC_BODY only (matches RDTSCP/3.80GHz within 0.3%!)
        const double f_wb = w->stg_func_body / st;
        // Basis B: Warm FUNC_BODY + ENCODE (upper bound if 100% of ENCODE scales with deferred)
        const double f_wbe = (w->stg_func_body + w->stg_encode) / st;
        // Basis C: Cold FUNC_BODY only vs total cold cycles (cyc_u + cyc_k)
        const double f_cb = w->stg_func_body / ct;
        // Basis D: Cold FUNC_BODY + ENCODE vs total cold cycles
        const double f_cbe = (w->stg_func_body + w->stg_encode) / ct;

        const struct { const char* tag; double f; } bases[4] = {
            { "w_fb", f_wb },
            { "w_fbe", f_wbe },
            { "c_fb", f_cb },
            { "c_fbe", f_cbe },
        };
        for (int b = 0; b < 4; b += 1)
        {
            const double f = bases[b].f;
            const double s_pfx = 1.0 / ((1.0 - f) + f / w->sp_def_prefix_8w);
            const double s_end = 1.0 / ((1.0 - f) + f / w->sp_def_jobend_8w);
            const double s_cs = 1.0 / ((1.0 - f) + f / w->sp_def_callsite_8w);
            const double s_orc = 1.0 / ((1.0 - f) + f / w->sp_def_oracle_8w);
            printf("%-8s  %-6s  %6.2f%%  %6.2f%%  %6.3fx  %6.3fx  %6.3fx  %6.3fx  %+5.2f%%\n",
                   w->name, bases[b].tag, f * 100.0, (1.0 - f) * 100.0,
                   s_pfx, s_end, s_cs, s_orc, (s_cs / s_end - 1.0) * 100.0);
        }
    }

    printf("\n=== 2. Sub-Census 1B (#5265): Phase-1 Serial Floor & Scan Throughput ===\n");
    printf("%-8s  %7s  %7s  %7s  %7s  %7s  %7s  %7s  %7s  %7s\n",
           "corpus", "tot_MB", "fast%", "w_ms", "w_%cyc", "c_ms", "c_%cyc", "c_flt%", "w_GB/s", "w_c/B");
    for (int i = 0; i < 4; i += 1)
    {
        const WfWorkloadData* w = &k_workloads[i];
        const double st = sum_stages(w);
        const double ct = w->cold_cyc_u + w->cold_cyc_k;
        const double dw = w->dir_warm_cyc_u + w->dir_warm_cyc_k;
        const double dc = w->dir_cold_cyc_u + w->dir_cold_cyc_k;
        const double w_gbs = w->dir_total_mb / w->dir_warm_ms; // MB / ms == GB/s
        const double w_cpb = w->dir_warm_cyc_u / w->dir_total_mb; // M cyc / MB == cyc/B
        printf("%-8s  %7.2f  %6.1f%%  %7.3f  %6.2f%%  %7.3f  %6.2f%%  %6.1f%%  %7.2f  %7.2f\n",
               w->name, w->dir_total_mb, 100.0 * w->dir_fast128_mb / w->dir_active_mb,
               w->dir_warm_ms, 100.0 * dw / st,
               w->dir_cold_ms, 100.0 * dc / ct,
               100.0 * (double)w->dir_cold_flt / (double)w->cold_flt,
               w_gbs, w_cpb);
    }

    printf("\n=== 3. Unified Moonshot B 8-Core Amdahl Ceiling (#5265 + #5226/#5306 + #5231) ===\n");
    printf("Models (8 cores):\n");
    printf("  T0_inf  : Hard physical floor: ONLY Phase-1 serial, rest -> 0 (infinite cores, 1/f_p1)\n");
    printf("  T0_8x   : Hard 8-core floor: ONLY Phase-1 serial, 100%% of remaining stock cycles scaled 8x\n");
    printf("  T1_opt  : Optimistic Moonshot B: Phase-1 + FILE_SCOPE + ELF_WRITE serial; full Phase-1 FE overlap credit;\n");
    printf("            FE remainder 8x; FUNC_BODY+ENCODE at #5306 CallSite-8W (sqlite3: eager 8x); 0 sync/T1M-replay cost\n");
    printf("  T1_orc  : Same as T1_opt, but FUNC_BODY+ENCODE at Oracle-8W (~7.98x)\n");
    printf("  T2_real : Realistic Moonshot B: Phase-1 replaces READ+0.5*PP (Phase-2 still lexes/interns/expands on 8 cores);\n");
    printf("            FILE_SCOPE + ELF_WRITE serial; #5306 CallSite-8W (sqlite3: eager 8x); cold extra cyc_k serial;\n");
    printf("            #5231 T1M serial replay estimated at ~60 cyc/distinct_name + 6 cyc/slot_fixup (outer d=8)\n\n");

    printf("%-8s  %-4s  %7s  %7s  %7s  %7s  %7s  %7s  %7s  %7s\n",
           "corpus", "mode", "stock_M", "p1_M", "fs+ew_M", "t1m_M", "T0_inf", "T0_8x", "T1_opt", "T2_real");
    for (int i = 0; i < 4; i += 1)
    {
        const WfWorkloadData* w = &k_workloads[i];
        const double st = sum_stages(w);
        const double ct = w->cold_cyc_u + w->cold_cyc_k;
        const double fe_all = w->stg_read + w->stg_lex + w->stg_intern + w->stg_pp + w->stg_struct;
        const double body_all = w->stg_func_body + w->stg_encode;
        const double def_sp_cs = (w->def_jobs > 1u) ? w->sp_def_callsite_8w : 8.0;
        const double def_sp_orc = (w->def_jobs > 1u) ? w->sp_def_oracle_8w : 8.0;
        const double fs_ew = w->stg_file_scope + w->stg_elf_write;
        // #5231 T1M serial replay estimate (M cycles) at outer d=8: 60 cyc/distinct_name + 6 cyc/unresolved_slot
        const double t1m_rep_m = ((double)w->t1m_out_d8_distinct * 60.0 + (double)w->t1m_out_d8_unres * 6.0) / 1e6;

        // --- WARM ---
        {
            const double p1 = w->dir_warm_cyc_u + w->dir_warm_cyc_k;
            const double t0_inf = st / p1;
            const double t0_8x = st / (p1 + (st - p1) / 8.0);
            const double fe_rem_opt = (fe_all > w->dir_warm_cyc_u) ? (fe_all - w->dir_warm_cyc_u) : 0.0;
            const double t1_opt_m = p1 + fs_ew + fe_rem_opt / 8.0 + body_all / def_sp_cs;
            const double t1_orc_m = p1 + fs_ew + fe_rem_opt / 8.0 + body_all / def_sp_orc;
            const double fe_real = w->stg_lex + w->stg_intern + 0.5 * w->stg_pp + w->stg_struct;
            const double t2_real_m = p1 + fs_ew + t1m_rep_m + fe_real / 8.0 + body_all / def_sp_cs;
            printf("%-8s  warm  %7.2f  %7.2f  %7.2f  %7.2f  %6.2fx  %6.2fx  %6.2fx  %6.2fx  (T1_orc=%.2fx, wall~%.2f..%.2f ms)\n",
                   w->name, st, p1, fs_ew, t1m_rep_m,
                   t0_inf, t0_8x, st / t1_opt_m, st / t2_real_m,
                   st / t1_orc_m, w->warm_ms / (st / t1_opt_m), w->warm_ms / (st / t2_real_m));
        }

        // --- COLD ---
        {
            const double p1 = w->dir_cold_cyc_u + w->dir_cold_cyc_k;
            const double extra_k = (w->cold_cyc_k > w->dir_cold_cyc_k) ? (w->cold_cyc_k - w->dir_cold_cyc_k) : 0.0;
            const double extra_u = (w->cold_cyc_u > st) ? (w->cold_cyc_u - st) : 0.0;
            const double t0_inf = ct / p1;
            const double t0_8x = ct / (p1 + (ct - p1) / 8.0);
            const double fe_rem_opt = (fe_all > w->dir_cold_cyc_u) ? (fe_all - w->dir_cold_cyc_u) : 0.0;
            // Optimistic cold: downstream kernel faults & extra_u scale 8x
            const double t1_opt_m = p1 + fs_ew + (fe_rem_opt + extra_k + extra_u) / 8.0 + body_all / def_sp_cs;
            const double t1_orc_m = p1 + fs_ew + (fe_rem_opt + extra_k + extra_u) / 8.0 + body_all / def_sp_orc;
            // Realistic cold: downstream kernel faults (mmap_lock/ELF write) stay serial
            const double fe_real = w->stg_lex + w->stg_intern + 0.5 * w->stg_pp + w->stg_struct;
            const double t2_real_m = p1 + fs_ew + extra_k + extra_u + t1m_rep_m + fe_real / 8.0 + body_all / def_sp_cs;
            printf("%-8s  cold  %7.2f  %7.2f  %7.2f  %7.2f  %6.2fx  %6.2fx  %6.2fx  %6.2fx  (T1_orc=%.2fx, wall~%.2f..%.2f ms)\n",
                   w->name, ct, p1, fs_ew, t1m_rep_m,
                   t0_inf, t0_8x, ct / t1_opt_m, ct / t2_real_m,
                   ct / t1_orc_m, w->cold_ms / (ct / t1_opt_m), w->cold_ms / (ct / t2_real_m));
        }
    }

    // Also print cold wall-ms Phase-1 floor directly
    printf("\n=== 4. Cold Wall-ms Direct Phase-1 Floor (Zero-Model Empirical Bound) ===\n");
    printf("%-8s  %8s  %8s  %7s  %8s  %8s\n",
           "corpus", "stock_ms", "p1_ms", "p1_%", "inf_cap", "8x_cap");
    for (int i = 0; i < 4; i += 1)
    {
        const WfWorkloadData* w = &k_workloads[i];
        const double inf_cap = w->cold_ms / w->dir_cold_ms;
        const double cap_8x = w->cold_ms / (w->dir_cold_ms + (w->cold_ms - w->dir_cold_ms) / 8.0);
        printf("%-8s  %8.3f  %8.3f  %6.2f%%  %7.2fx  %7.2fx\n",
               w->name, w->cold_ms, w->dir_cold_ms, 100.0 * w->dir_cold_ms / w->cold_ms, inf_cap, cap_8x);
    }

    return 0;
}
