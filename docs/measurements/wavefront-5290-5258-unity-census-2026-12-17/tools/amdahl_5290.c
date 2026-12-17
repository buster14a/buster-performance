// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exact per-shard median stage aggregator + 8-core LPT/Amdahl ceiling calculator for #5290.
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SHARDS 1024
#define MAX_REPS   32
#define MAX_ISO    1024
#define TSC_MHZ    3800.0

typedef struct ShardAgg
{
    uint32_t shard_id;
    uint32_t is_c;
    uint32_t files;
    uint32_t raw_bytes;
    uint64_t raw_toks;
    uint64_t exp_toks;
    uint32_t fns_immed;
    uint32_t fns_defer;
    uint64_t mops_immed;
    uint64_t mops_defer;
    char     path[256];
    int      nreps;
    double   open_read[MAX_REPS];
    double   lex_pure[MAX_REPS];
    double   intern[MAX_REPS];
    double   pp[MAX_REPS];
    double   strct[MAX_REPS];
    double   file_scope[MAX_REPS];
    double   func_immed[MAX_REPS];
    double   func_defer[MAX_REPS];
    double   enc_immed[MAX_REPS];
    double   enc_defer[MAX_REPS];
    double   total[MAX_REPS];
    // Medians
    double   m_open_read, m_lex_pure, m_intern, m_pp, m_struct;
    double   m_file_scope, m_func_immed, m_func_defer, m_enc_immed, m_enc_defer, m_total;
    int      iso_pass; // 1=PASS, 0=FAIL, -1=unknown
    bool     silent_macro_bug;
} ShardAgg;

typedef struct IsoRow
{
    char path[256];
    int  pass;
} IsoRow;

static int cmp_dbl(const void* a, const void* b)
{
    const double da = *(const double*)a;
    const double db = *(const double*)b;
    return (da < db) ? -1 : (da > db ? 1 : 0);
}

static double med(double* a, int n)
{
    double r = 0.0;
    if (n > 0)
    {
        double tmp[MAX_REPS];
        int k = n > MAX_REPS ? MAX_REPS : n;
        memcpy(tmp, a, (size_t)k * sizeof(double));
        qsort(tmp, (size_t)k, sizeof(double), cmp_dbl);
        r = (k & 1) ? tmp[k / 2] : 0.5 * (tmp[k / 2 - 1] + tmp[k / 2]);
    }
    return r;
}

static int cmp_shard_desc(const void* a, const void* b)
{
    const ShardAgg* const* sa = (const ShardAgg* const*)a;
    const ShardAgg* const* sb = (const ShardAgg* const*)b;
    if ((*sa)->m_total < (*sb)->m_total) return 1;
    if ((*sa)->m_total > (*sb)->m_total) return -1;
    return 0;
}

static double lpt_schedule(const ShardAgg** items, int count, int nworkers, double* out_workers)
{
    double w[16];
    for (int i = 0; i < nworkers; i++) w[i] = 0.0;
    for (int i = 0; i < count; i++)
    {
        int best = 0;
        for (int j = 1; j < nworkers; j++)
        {
            if (w[j] < w[best]) best = j;
        }
        w[best] += items[i]->m_total;
    }
    double mx = 0.0;
    for (int i = 0; i < nworkers; i++)
    {
        if (w[i] > mx) mx = w[i];
        if (out_workers) out_workers[i] = w[i];
    }
    return mx;
}

int main(int argc, char** argv)
{
    int ret = 0;
    if (argc < 4)
    {
        fprintf(stderr, "usage: %s LABEL TIMING_TSV STOCK_MS [ISO_TSV] [IS_COLD(0|1)] [TOP_K]\n", argv[0]);
        ret = 2;
    }
    else
    {
        const char* label = argv[1];
        const char* tsv_path = argv[2];
        const double stock_ms = strtod(argv[3], NULL);
        const char* iso_path = (argc >= 5 && strcmp(argv[4], "-") != 0) ? argv[4] : NULL;
        const int is_cold = (argc >= 6) ? atoi(argv[5]) : 0;
        const int top_k = (argc >= 7) ? atoi(argv[6]) : 12;

        static IsoRow iso[MAX_ISO];
        int niso = 0;
        if (iso_path)
        {
            FILE* fi = fopen(iso_path, "r");
            if (fi)
            {
                char line[2048];
                (void)fgets(line, sizeof(line), fi);
                while (fgets(line, sizeof(line), fi) && niso < MAX_ISO)
                {
                    char* cols[8];
                    int nc = 0;
                    char* p = line;
                    while (nc < 8)
                    {
                        cols[nc++] = p;
                        char* t = strchr(p, '\t');
                        if (!t) break;
                        *t = '\0';
                        p = t + 1;
                    }
                    if (nc >= 5)
                    {
                        char* nl = strchr(cols[4], '\n');
                        if (nl) *nl = '\0';
                        snprintf(iso[niso].path, sizeof(iso[niso].path), "%s", cols[4]);
                        iso[niso].pass = (strcmp(cols[1], "PASS") == 0) ? 1 : 0;
                        niso++;
                    }
                }
                fclose(fi);
            }
        }

        static ShardAgg shards[MAX_SHARDS];
        int nshards = 0;
        double elf_w[MAX_REPS], init_w[MAX_REPS], tot_c[MAX_REPS], pop_w[MAX_REPS], def_ovh[MAX_REPS];
        int n_elf = 0, n_init = 0, n_totc = 0, n_pop = 0, n_def = 0;
        char io_stats_str[256] = "";

        FILE* f = fopen(tsv_path, "r");
        if (!f) { perror("fopen timing tsv"); ret = 1; }
        else
        {
            char line[2048];
            (void)fgets(line, sizeof(line), f); // header
            while (fgets(line, sizeof(line), f))
            {
                char* cols[24];
                int nc = 0;
                char* p = line;
                while (nc < 24)
                {
                    cols[nc++] = p;
                    char* t = strchr(p, '\t');
                    if (!t) break;
                    *t = '\0';
                    p = t + 1;
                }
                if (nc < 23) continue;
                char* nl = strchr(cols[22], '\n');
                if (nl) *nl = '\0';
                const uint32_t sid = (uint32_t)strtoul(cols[1], NULL, 10);
                const double val_tot = strtod(cols[21], NULL);
                if (sid == 65534u) { if (n_elf < MAX_REPS) elf_w[n_elf++] = val_tot; continue; }
                if (sid == 65535u) { if (n_init < MAX_REPS) init_w[n_init++] = val_tot; continue; }
                if (sid == 65533u) { if (n_totc < MAX_REPS) tot_c[n_totc++] = val_tot; continue; }
                if (sid == 65532u) { if (n_pop < MAX_REPS) pop_w[n_pop++] = val_tot; continue; }
                if (sid == 65531u) { if (n_def < MAX_REPS) def_ovh[n_def++] = val_tot; continue; }
                if (sid == 65530u) { snprintf(io_stats_str, sizeof(io_stats_str), "%s", cols[22]); continue; }

                int idx = -1;
                for (int i = 0; i < nshards; i++)
                {
                    if (shards[i].shard_id == sid) { idx = i; break; }
                }
                if (idx < 0 && nshards < MAX_SHARDS)
                {
                    idx = nshards++;
                    memset(&shards[idx], 0, sizeof(ShardAgg));
                    shards[idx].shard_id = sid;
                    shards[idx].is_c = (uint32_t)strtoul(cols[2], NULL, 10);
                    shards[idx].files = (uint32_t)strtoul(cols[3], NULL, 10);
                    shards[idx].raw_bytes = (uint32_t)strtoul(cols[4], NULL, 10);
                    shards[idx].raw_toks = strtoull(cols[5], NULL, 10);
                    shards[idx].exp_toks = strtoull(cols[6], NULL, 10);
                    shards[idx].fns_immed = (uint32_t)strtoul(cols[7], NULL, 10);
                    shards[idx].fns_defer = (uint32_t)strtoul(cols[8], NULL, 10);
                    shards[idx].mops_immed = strtoull(cols[9], NULL, 10);
                    shards[idx].mops_defer = strtoull(cols[10], NULL, 10);
                    snprintf(shards[idx].path, sizeof(shards[idx].path), "%s", cols[22]);
                    shards[idx].iso_pass = -1;
                }
                if (idx >= 0 && shards[idx].nreps < MAX_REPS)
                {
                    int r = shards[idx].nreps++;
                    shards[idx].open_read[r] = strtod(cols[11], NULL);
                    shards[idx].lex_pure[r] = strtod(cols[12], NULL);
                    shards[idx].intern[r] = strtod(cols[13], NULL);
                    shards[idx].pp[r] = strtod(cols[14], NULL);
                    shards[idx].strct[r] = strtod(cols[15], NULL);
                    shards[idx].file_scope[r] = strtod(cols[16], NULL);
                    shards[idx].func_immed[r] = strtod(cols[17], NULL);
                    shards[idx].func_defer[r] = strtod(cols[18], NULL);
                    shards[idx].enc_immed[r] = strtod(cols[19], NULL);
                    shards[idx].enc_defer[r] = strtod(cols[20], NULL);
                    shards[idx].total[r] = val_tot;
                }
            }
            fclose(f);

            const double m_elf = med(elf_w, n_elf);
            const double m_init = med(init_w, n_init);
            const double m_totc = med(tot_c, n_totc);
            const double m_pop = med(pop_w, n_pop);
            const double m_defovh = med(def_ovh, n_def);

            // Match isolation status & compute medians
            double h_tot = 0.0, c_tot = 0.0;
            double stg[10] = {0};
            const ShardAgg* c_list[MAX_SHARDS];
            const ShardAgg* clean_list[MAX_SHARDS];
            int nc_shards = 0, nclean = 0, nfail = 0;
            double clean_tsc = 0.0, fail_tsc = 0.0, silent_tsc = 0.0;
            uint64_t clean_toks = 0u, fail_toks = 0u, h_toks = 0u, c_toks = 0u;

            for (int i = 0; i < nshards; i++)
            {
                ShardAgg* s = &shards[i];
                s->m_open_read = med(s->open_read, s->nreps);
                s->m_lex_pure = med(s->lex_pure, s->nreps);
                s->m_intern = med(s->intern, s->nreps);
                s->m_pp = med(s->pp, s->nreps);
                s->m_struct = med(s->strct, s->nreps);
                s->m_file_scope = med(s->file_scope, s->nreps);
                s->m_func_immed = med(s->func_immed, s->nreps);
                s->m_func_defer = med(s->func_defer, s->nreps);
                s->m_enc_immed = med(s->enc_immed, s->nreps);
                s->m_enc_defer = med(s->enc_defer, s->nreps);
                s->m_total = med(s->total, s->nreps);

                stg[0] += s->m_open_read; stg[1] += s->m_lex_pure; stg[2] += s->m_intern;
                stg[3] += s->m_pp; stg[4] += s->m_struct; stg[5] += s->m_file_scope;
                stg[6] += s->m_func_immed; stg[7] += s->m_func_defer;
                stg[8] += s->m_enc_immed; stg[9] += s->m_enc_defer;

                if (s->is_c)
                {
                    c_tot += s->m_total;
                    c_toks += s->exp_toks;
                    c_list[nc_shards++] = s;
                    // Match isolation by path (handle <root_tail> matching #<tail>)
                    for (int j = 0; j < niso; j++)
                    {
                        if (strcmp(s->path, iso[j].path) == 0 ||
                            (strcmp(s->path, "<root_tail>") == 0 && strstr(iso[j].path, "#<tail>") != NULL))
                        {
                            s->iso_pass = iso[j].pass;
                            break;
                        }
                    }
                    // Flag known silent macro drop (linux_demon.c / demon_inc.c in raddbg)
                    if (strstr(label, "raddbg") && (strstr(s->path, "demon_inc.c") || strstr(s->path, "linux_demon.c")))
                    {
                        s->silent_macro_bug = true;
                    }
                    if (s->iso_pass == 1)
                    {
                        if (s->silent_macro_bug) silent_tsc += s->m_total;
                        clean_tsc += s->m_total;
                        clean_toks += s->exp_toks;
                        clean_list[nclean++] = s;
                    }
                    else if (s->iso_pass == 0)
                    {
                        fail_tsc += s->m_total;
                        fail_toks += s->exp_toks;
                        nfail++;
                    }
                }
                else
                {
                    h_tot += s->m_total;
                    h_toks += s->exp_toks;
                }
            }

            qsort(c_list, (size_t)nc_shards, sizeof(ShardAgg*), cmp_shard_desc);
            qsort(clean_list, (size_t)nclean, sizeof(ShardAgg*), cmp_shard_desc);

            double w8[16] = {0};
            const double lpt8_all = lpt_schedule(c_list, nc_shards, 8, w8);
            const double lpt8_clean = lpt_schedule(clean_list, nclean, 8, NULL);
            const double max_sh = (nc_shards > 0) ? c_list[0]->m_total : 0.0;

            const double sum_acct = h_tot + c_tot + m_elf + m_pop + m_defovh;
            const double denom_1t = is_cold ? (m_init + m_totc) : m_totc;
            const double serial_base = h_tot + m_elf + m_defovh + (is_cold ? (m_init + m_pop) : 0.0);
            const double t8_ideal_all = serial_base + lpt8_all;
            const double t8_unhoisted = serial_base + fail_tsc + lpt8_clean;
            const double t8_strict_clean = serial_base + fail_tsc + silent_tsc + lpt8_clean; // approx if demon also serialized
            const double sp_ideal_all = (t8_ideal_all > 0.0) ? (denom_1t / t8_ideal_all) : 1.0;
            const double sp_unhoisted = (t8_unhoisted > 0.0) ? (denom_1t / t8_unhoisted) : 1.0;

            // Convert to ms at 3.800 GHz invariant TSC
            const double k = 1.0 / (TSC_MHZ * 1000.0);
            const double probe_1t_ms = denom_1t * k;

            printf("================ %s (cold=%d, reps=%d) ================\n", label, is_cold, n_totc);
            printf("Reconciliation: stock_ms=%.3f  probe_1T_ms=%.3f (overhead=%+.2f%%)  sum_acct/totc=%.2f%%\n",
                   stock_ms, probe_1t_ms, stock_ms > 0 ? 100.0 * (probe_1t_ms - stock_ms) / stock_ms : 0.0,
                   m_totc > 0 ? 100.0 * sum_acct / m_totc : 0.0);
            if (io_stats_str[0]) printf("IO_STATS: %s\n", io_stats_str);
            printf("Breakdown (ms @ 3.800GHz | %% of 1T):\n");
            printf("  INIT=%.3f ms (%.1f%%)  H_PREAMBLE=%.3f ms (%.1f%%)  C_SHARDS=%d -> %.3f ms (%.1f%%)  ELF_WRITE=%.3f ms (%.1f%%)  THP_POP=%.3f ms  DEF_OVH=%.3f ms\n",
                   (is_cold ? m_init : 0.0) * k, 100.0 * (is_cold ? m_init : 0.0) / denom_1t,
                   h_tot * k, 100.0 * h_tot / denom_1t,
                   nc_shards, c_tot * k, 100.0 * c_tot / denom_1t,
                   m_elf * k, 100.0 * m_elf / denom_1t, m_pop * k, m_defovh * k);
            printf("Stages (ms @ 3.800GHz): OPEN_READ=%.3f LEX_PURE=%.3f INTERN=%.3f PP=%.3f STRUCT=%.3f FILE_SCOPE=%.3f FN_IMMED=%.3f FN_DEFER=%.3f ENC_IMMED=%.3f ENC_DEFER=%.3f\n",
                   stg[0]*k, stg[1]*k, stg[2]*k, stg[3]*k, stg[4]*k, stg[5]*k, stg[6]*k, stg[7]*k, stg[8]*k, stg[9]*k);
            printf("8-Core LPT over ALL %d .c shards:\n", nc_shards);
            printf("  max_shard=%.3f ms (%.1f%% of C_SHARDS, %.1f%% of 1T) [%s]\n",
                   max_sh * k, c_tot > 0 ? 100.0 * max_sh / c_tot : 0.0, 100.0 * max_sh / denom_1t,
                   nc_shards > 0 ? c_list[0]->path : "-");
            printf("  LPT_8W=%.3f ms (eff=%.1f%%)  workers=[%.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f] ms\n",
                   lpt8_all * k, lpt8_all > 0 ? 100.0 * c_tot / (8.0 * lpt8_all) : 0.0,
                   w8[0]*k, w8[1]*k, w8[2]*k, w8[3]*k, w8[4]*k, w8[5]*k, w8[6]*k, w8[7]*k);
            printf("  IDEAL 8-Core Ceiling (zero merge/fork/sync ovh, ALL shards hoisted): T_8W=%.3f ms -> %.2fx\n",
                   t8_ideal_all * k, sp_ideal_all);
            if (niso > 0)
            {
                const double clean_pct_cyc = c_tot > 0 ? 100.0 * clean_tsc / c_tot : 0.0;
                const double strict_pct_cyc = c_tot > 0 ? 100.0 * (clean_tsc - silent_tsc) / c_tot : 0.0;
                const double clean_pct_tok = c_toks > 0 ? 100.0 * (double)clean_toks / (double)c_toks : 0.0;
                printf("Isolation Gate (.h-only, clang -fsyntax-only):\n");
                printf("  H_toks=%llu C_toks=%llu | PASS=%d/%d shards (%.1f%%) | exp_toks=%llu/%llu (%.1f%%; fail=%llu) | cycles=%.1f%% (strict minus silent-macro=%.1f%%)\n", (unsigned long long)h_toks, (unsigned long long)c_toks,
                       nclean, nclean + nfail, (nclean + nfail) > 0 ? 100.0 * nclean / (nclean + nfail) : 0.0,
                       (unsigned long long)clean_toks, (unsigned long long)c_toks, clean_pct_tok, (unsigned long long)fail_toks, clean_pct_cyc, strict_pct_cyc);
                printf("  UNHOISTED Ceiling (only PASS shards parallel, FAIL serial): T_8W=%.3f ms -> %.2fx (strict=%.2fx)\n",
                       t8_unhoisted * k, sp_unhoisted, denom_1t / t8_strict_clean);
            }
            printf("Top-%d .c Shards (ms @ 3.800GHz):\n", top_k);
            printf("  %-4s %-4s %7s %7s %6s %6s %6s %6s %6s %6s %6s  %s\n",
                   "ISO", "ID", "TOTAL", "%1T", "IO", "LEX", "INT+PP", "FS+ST", "FN_IM", "FN_DF", "ENC", "PATH");
            for (int i = 0; i < nc_shards && i < top_k; i++)
            {
                const ShardAgg* s = c_list[i];
                const char* iso_s = (s->iso_pass == 1) ? (s->silent_macro_bug ? "SIL!" : "PASS") : (s->iso_pass == 0 ? "FAIL" : "----");
                printf("  %-4s %-4u %7.3f %6.1f%% %6.3f %6.3f %6.3f %6.3f %6.3f %6.3f %6.3f  %s\n",
                       iso_s, s->shard_id, s->m_total * k, 100.0 * s->m_total / denom_1t,
                       s->m_open_read * k, s->m_lex_pure * k,
                       (s->m_intern + s->m_pp) * k, (s->m_file_scope + s->m_struct) * k,
                       s->m_func_immed * k, s->m_func_defer * k,
                       (s->m_enc_immed + s->m_enc_defer) * k, s->path);
            }
            printf("\n");
        }
    }
    return ret;
}
