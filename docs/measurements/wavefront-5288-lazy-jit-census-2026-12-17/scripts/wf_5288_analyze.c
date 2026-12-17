// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone C census aggregator & lazy-JIT projection calculator for buster#5288.
#define _GNU_SOURCE
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FNS 65536u
#define MAX_COUNTS_FILES 16u

typedef struct FnRow FnRow;
struct FnRow
{
    uint32_t gid;
    char unit[128];
    uint32_t tu_fn_idx;
    char name[192];
    uint8_t is_static;
    uint8_t is_deferred;
    uint8_t addr_taken;
    uint32_t body_tokens;
    uint32_t mops;
    uint32_t text_bytes;
    uint64_t body_rdtsc;
    uint64_t tile_enc_rdtsc;
    uint64_t direct_enc_rdtsc;
    uint64_t perfn_body_rdtsc;
    uint64_t perfn_enc_rdtsc;
    uint64_t exec_count;
    bool present;
};

static FnRow g_fns[MAX_FNS];
static uint32_t g_fn_order[MAX_FNS];
static uint32_t g_fn_n = 0u;

static bool load_meta(const char* path, bool is_perfn)
{
    bool ok = false;
    FILE* const fp = fopen(path, "rb");
    if (fp != NULL)
    {
        char line[1024];
        ok = true;
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (line[0] == '#' || line[0] == '\n' || line[0] == '\0')
            {
                continue;
            }
            unsigned gid = 0u;
            char unit[128] = { 0 };
            unsigned tu_idx = 0u;
            char name[192] = { 0 };
            unsigned is_st = 0u;
            unsigned is_def = 0u;
            unsigned at = 0u;
            unsigned btok = 0u;
            unsigned mops = 0u;
            unsigned tbytes = 0u;
            unsigned long long body_t = 0ull;
            unsigned long long tile_e = 0ull;
            unsigned long long dir_e = 0ull;
            const int nf = sscanf(
                line,
                "%u\t%127[^\t]\t%u\t%191[^\t]\t%u\t%u\t%u\t%u\t%u\t%u\t%llu\t%llu\t%llu",
                &gid, unit, &tu_idx, name, &is_st, &is_def, &at, &btok, &mops, &tbytes, &body_t, &tile_e, &dir_e);
            if (nf < 13 || gid >= MAX_FNS)
            {
                fprintf(stderr, "parse error in %s: %s\n", path, line);
                ok = false;
                break;
            }
            if (!is_perfn)
            {
                FnRow* const r = &g_fns[gid];
                if (r->present)
                {
                    fprintf(stderr, "duplicate gid %u in %s\n", gid, path);
                    ok = false;
                    break;
                }
                r->gid = gid;
                snprintf(r->unit, sizeof(r->unit), "%s", unit);
                r->tu_fn_idx = tu_idx;
                snprintf(r->name, sizeof(r->name), "%s", name);
                r->is_static = (uint8_t)is_st;
                r->is_deferred = (uint8_t)is_def;
                r->addr_taken = (uint8_t)at;
                r->body_tokens = btok;
                r->mops = mops;
                r->text_bytes = tbytes;
                r->body_rdtsc = (uint64_t)body_t;
                r->tile_enc_rdtsc = (uint64_t)tile_e;
                r->direct_enc_rdtsc = (uint64_t)dir_e;
                r->present = true;
                g_fn_order[g_fn_n++] = gid;
            }
            else
            {
                FnRow* const r = &g_fns[gid];
                if (!r->present || strcmp(r->name, name) != 0 || r->body_tokens != btok)
                {
                    fprintf(stderr, "perfn mismatch at gid %u (%s vs %s, tok %u vs %u)\n",
                            gid, r->name, name, r->body_tokens, btok);
                    ok = false;
                    break;
                }
                r->perfn_body_rdtsc = (uint64_t)body_t;
                r->perfn_enc_rdtsc = (uint64_t)dir_e;
            }
        }
        fclose(fp);
    }
    return ok;
}

static bool verify_exec_map(const char* path)
{
    bool ok = false;
    FILE* const fp = fopen(path, "rb");
    if (fp != NULL)
    {
        char line[1024];
        uint32_t seen = 0u;
        ok = true;
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (line[0] == '#' || line[0] == '\n' || line[0] == '\0')
            {
                continue;
            }
            unsigned gid = 0u;
            char unit[128] = { 0 };
            unsigned tu_idx = 0u;
            char name[192] = { 0 };
            unsigned is_st = 0u;
            unsigned is_def = 0u;
            unsigned at = 0u;
            unsigned btok = 0u;
            const int nf = sscanf(
                line, "%u\t%127[^\t]\t%u\t%191[^\t]\t%u\t%u\t%u\t%u",
                &gid, unit, &tu_idx, name, &is_st, &is_def, &at, &btok);
            if (nf < 8 || gid >= MAX_FNS || !g_fns[gid].present ||
                strcmp(g_fns[gid].unit, unit) != 0 ||
                strcmp(g_fns[gid].name, name) != 0 ||
                g_fns[gid].body_tokens != btok)
            {
                fprintf(stderr, "exec-map mismatch at gid %u (%s:%s)\n", gid, unit, name);
                ok = false;
                break;
            }
            seen += 1u;
        }
        fclose(fp);
        if (ok && seen != g_fn_n)
        {
            fprintf(stderr, "exec-map count mismatch: %u vs meta %u\n", seen, g_fn_n);
            ok = false;
        }
    }
    return ok;
}

static bool load_counts(const char* path)
{
    bool ok = false;
    FILE* const fp = fopen(path, "rb");
    if (fp != NULL)
    {
        char line[256];
        ok = true;
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            unsigned gid = 0u;
            unsigned long long cnt = 0ull;
            if (sscanf(line, "%u\t%llu", &gid, &cnt) == 2)
            {
                if (gid < MAX_FNS && g_fns[gid].present)
                {
                    g_fns[gid].exec_count += (uint64_t)cnt;
                }
                else
                {
                    fprintf(stderr, "warning: count for unknown gid %u in %s\n", gid, path);
                }
            }
        }
        fclose(fp);
    }
    return ok;
}

static void load_unit_pruned(const char* path, uint64_t* out_pruned_fns, uint64_t* out_pruned_toks, uint64_t* out_rdtscp_ovh)
{
    *out_pruned_fns = 0u;
    *out_pruned_toks = 0u;
    *out_rdtscp_ovh = 0u;
    FILE* const fp = fopen(path, "rb");
    if (fp != NULL)
    {
        char line[512];
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            char unit[128];
            unsigned long long lf = 0ull, pf = 0ull, pt = 0ull, tu = 0ull, st = 0ull, sb = 0ull, se = 0ull, ov = 0ull;
            if (sscanf(line, "%127[^\t]\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu",
                       unit, &lf, &pf, &pt, &tu, &st, &sb, &se, &ov) == 9)
            {
                *out_pruned_fns += (uint64_t)pf;
                *out_pruned_toks += (uint64_t)pt;
                if (*out_rdtscp_ovh == 0u || ov < *out_rdtscp_ovh)
                {
                    *out_rdtscp_ovh = (uint64_t)ov;
                }
            }
        }
        fclose(fp);
    }
}

typedef struct TopEntry TopEntry;
struct TopEntry
{
    uint32_t gid;
    uint64_t key;
};

static int cmp_top_desc(const void* a, const void* b)
{
    const TopEntry* const ea = (const TopEntry*)a;
    const TopEntry* const eb = (const TopEntry*)b;
    int res = 0;
    if (ea->key < eb->key)
    {
        res = 1;
    }
    else if (ea->key > eb->key)
    {
        res = -1;
    }
    return res;
}

int main(int argc, char** argv)
{
    int rc = 0;
    const char* label = "workload";
    const char* meta_path = NULL;
    const char* perfn_path = NULL;
    const char* exec_map_path = NULL;
    const char* unit_path = NULL;
    const char* counts_paths[MAX_COUNTS_FILES];
    uint32_t counts_n = 0u;

    double compile_cold_ms = 0.0;
    double compile_warm_ms = 0.0;
    double link_ms = 0.0;
    double run_ms = 0.0;
    double perf_ref_mcyc = 0.0;
    double perf_body_mcyc = 0.0;
    double perf_enc_mcyc = 0.0;
    double perf_struct_mcyc = 0.0;
    double perf_elf_mcyc = 0.0;
    double freq_ghz = 5.30;
    double oh_5255_ms = 0.30;
    bool tsv_row = false;

    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--label") == 0 && i + 1 < argc) { label = argv[++i]; }
        else if (strcmp(argv[i], "--meta") == 0 && i + 1 < argc) { meta_path = argv[++i]; }
        else if (strcmp(argv[i], "--meta-perfn") == 0 && i + 1 < argc) { perfn_path = argv[++i]; }
        else if (strcmp(argv[i], "--exec-map") == 0 && i + 1 < argc) { exec_map_path = argv[++i]; }
        else if (strcmp(argv[i], "--unit") == 0 && i + 1 < argc) { unit_path = argv[++i]; }
        else if (strcmp(argv[i], "--counts") == 0 && i + 1 < argc && counts_n < MAX_COUNTS_FILES) { counts_paths[counts_n++] = argv[++i]; }
        else if (strcmp(argv[i], "--compile-cold-ms") == 0 && i + 1 < argc) { compile_cold_ms = atof(argv[++i]); }
        else if (strcmp(argv[i], "--compile-warm-ms") == 0 && i + 1 < argc) { compile_warm_ms = atof(argv[++i]); }
        else if (strcmp(argv[i], "--link-ms") == 0 && i + 1 < argc) { link_ms = atof(argv[++i]); }
        else if (strcmp(argv[i], "--run-ms") == 0 && i + 1 < argc) { run_ms = atof(argv[++i]); }
        else if (strcmp(argv[i], "--perf-ref-mcyc") == 0 && i + 1 < argc) { perf_ref_mcyc = atof(argv[++i]); }
        else if (strcmp(argv[i], "--perf-body-mcyc") == 0 && i + 1 < argc) { perf_body_mcyc = atof(argv[++i]); }
        else if (strcmp(argv[i], "--perf-enc-mcyc") == 0 && i + 1 < argc) { perf_enc_mcyc = atof(argv[++i]); }
        else if (strcmp(argv[i], "--perf-struct-mcyc") == 0 && i + 1 < argc) { perf_struct_mcyc = atof(argv[++i]); }
        else if (strcmp(argv[i], "--perf-elf-mcyc") == 0 && i + 1 < argc) { perf_elf_mcyc = atof(argv[++i]); }
        else if (strcmp(argv[i], "--freq-ghz") == 0 && i + 1 < argc) { freq_ghz = atof(argv[++i]); }
        else if (strcmp(argv[i], "--oh-5255-ms") == 0 && i + 1 < argc) { oh_5255_ms = atof(argv[++i]); }
        else if (strcmp(argv[i], "--tsv") == 0) { tsv_row = true; }
    }

    if (meta_path == NULL || counts_n == 0u)
    {
        fprintf(stderr, "usage: wf_5288_analyze --meta FILE --counts FILE [--counts ...] [--exec-map FILE] [--meta-perfn FILE] [--unit FILE] [timings...]\n");
        rc = 2;
    }
    else if (!load_meta(meta_path, false))
    {
        rc = 1;
    }
    else if (perfn_path != NULL && !load_meta(perfn_path, true))
    {
        rc = 1;
    }
    else if (exec_map_path != NULL && !verify_exec_map(exec_map_path))
    {
        rc = 1;
    }
    else
    {
        for (uint32_t c = 0u; c < counts_n; c += 1u)
        {
            if (!load_counts(counts_paths[c]))
            {
                fprintf(stderr, "failed to load counts: %s\n", counts_paths[c]);
                rc = 1;
                break;
            }
        }
    }

    if (rc == 0)
    {
        uint64_t pruned_fns = 0u, pruned_toks = 0u, rdtscp_ovh = 0u;
        if (unit_path != NULL)
        {
            load_unit_pruned(unit_path, &pruned_fns, &pruned_toks, &rdtscp_ovh);
        }

        uint64_t n_total = g_fn_n;
        uint64_t n_exec = 0u, n_hot = 0u, n_unexec = 0u;
        uint64_t n_unexec_nonat = 0u, n_at_total = 0u, n_at_unexec = 0u;
        uint64_t total_calls = 0u;

        uint64_t tok_total = 0u, tok_exec = 0u, tok_unexec = 0u, tok_unexec_nonat = 0u;
        uint64_t mops_total = 0u, mops_unexec = 0u;
        uint64_t text_total = 0u, text_exec = 0u, text_unexec = 0u, text_unexec_nonat = 0u;
        uint64_t body_total = 0u, body_unexec = 0u, body_unexec_nonat = 0u;
        uint64_t enc_total = 0u, enc_unexec = 0u, enc_unexec_nonat = 0u;
        uint64_t perfn_be_total = 0u, perfn_be_unexec = 0u;

        TopEntry* const top_unexec = (TopEntry*)calloc(n_total > 0u ? n_total : 1u, sizeof(TopEntry));
        TopEntry* const top_exec = (TopEntry*)calloc(n_total > 0u ? n_total : 1u, sizeof(TopEntry));
        uint32_t nu_idx = 0u, ne_idx = 0u;

        for (uint32_t i = 0u; i < g_fn_n; i += 1u)
        {
            const FnRow* const r = &g_fns[g_fn_order[i]];
            const uint64_t be = r->body_rdtsc + r->tile_enc_rdtsc;
            const uint64_t pbe = r->perfn_body_rdtsc + r->perfn_enc_rdtsc;

            tok_total += r->body_tokens;
            mops_total += r->mops;
            text_total += r->text_bytes;
            body_total += r->body_rdtsc;
            enc_total += r->tile_enc_rdtsc;
            perfn_be_total += pbe;
            total_calls += r->exec_count;
            if (r->addr_taken) { n_at_total += 1u; }

            if (r->exec_count >= 1u)
            {
                n_exec += 1u;
                if (r->exec_count >= 10u) { n_hot += 1u; }
                tok_exec += r->body_tokens;
                text_exec += r->text_bytes;
                top_exec[ne_idx++] = (TopEntry){ .gid = r->gid, .key = be };
            }
            else
            {
                n_unexec += 1u;
                tok_unexec += r->body_tokens;
                mops_unexec += r->mops;
                text_unexec += r->text_bytes;
                body_unexec += r->body_rdtsc;
                enc_unexec += r->tile_enc_rdtsc;
                perfn_be_unexec += pbe;
                top_unexec[nu_idx++] = (TopEntry){ .gid = r->gid, .key = be };
                if (r->addr_taken)
                {
                    n_at_unexec += 1u;
                }
                else
                {
                    n_unexec_nonat += 1u;
                    tok_unexec_nonat += r->body_tokens;
                    text_unexec_nonat += r->text_bytes;
                    body_unexec_nonat += r->body_rdtsc;
                    enc_unexec_nonat += r->tile_enc_rdtsc;
                }
            }
        }

        const uint64_t be_total = body_total + enc_total;
        const uint64_t be_unexec = body_unexec + enc_unexec;
        const uint64_t be_unexec_nonat = body_unexec_nonat + enc_unexec_nonat;

        const double pct_fn_unexec = n_total > 0u ? (100.0 * (double)n_unexec / (double)n_total) : 0.0;
        const double pct_fn_exec = n_total > 0u ? (100.0 * (double)n_exec / (double)n_total) : 0.0;
        const double pct_fn_hot = n_total > 0u ? (100.0 * (double)n_hot / (double)n_total) : 0.0;
        const double pct_tok_unexec = tok_total > 0u ? (100.0 * (double)tok_unexec / (double)tok_total) : 0.0;
        const double pct_text_unexec = text_total > 0u ? (100.0 * (double)text_unexec / (double)text_total) : 0.0;
        const double pct_be_unexec = be_total > 0u ? (100.0 * (double)be_unexec / (double)be_total) : 0.0;
        const double pct_body_unexec = body_total > 0u ? (100.0 * (double)body_unexec / (double)body_total) : 0.0;
        const double pct_enc_unexec = enc_total > 0u ? (100.0 * (double)enc_unexec / (double)enc_total) : 0.0;
        const double pct_perfn_be_unexec = perfn_be_total > 0u ? (100.0 * (double)perfn_be_unexec / (double)perfn_be_total) : 0.0;
        const double pct_be_unexec_nonat = be_total > 0u ? (100.0 * (double)be_unexec_nonat / (double)be_total) : 0.0;
        const double pct_text_unexec_nonat = text_total > 0u ? (100.0 * (double)text_unexec_nonat / (double)text_total) : 0.0;

        // Effective clock & stage time calibration from --perf-stages hardware cycles.
        // Note: perf_ref_mcyc is in 10^6 cycles and compile_warm_ms is in 10^-3 s, so ratio is directly in GHz (10^9 cyc/s).
        if (compile_warm_ms > 0.0 && perf_ref_mcyc > 0.0)
        {
            freq_ghz = perf_ref_mcyc / compile_warm_ms;
        }
        const double cyc_per_ms = freq_ghz * 1.0e6;
        const double be_stage_ms = perf_ref_mcyc > 0.0
            ? ((perf_body_mcyc + perf_enc_mcyc) * 1.0e6 / cyc_per_ms)
            : (compile_cold_ms * 0.50);
        const double elf_stage_ms = perf_ref_mcyc > 0.0
            ? (perf_elf_mcyc * 1.0e6 / cyc_per_ms)
            : 0.0;
        const double struct_cyc_per_tok = (perf_struct_mcyc > 0.0 && tok_total > 0u)
            ? ((perf_struct_mcyc * 1.0e6) / (double)tok_total)
            : 1.5;

        // Gross compile saving when exec == 0 stay as 8-byte lazy stubs.
        const double gross_save_be_ms = be_stage_ms * (pct_be_unexec / 100.0);
        const double gross_save_be_nonat_ms = be_stage_ms * (pct_be_unexec_nonat / 100.0);
        // Stub emission & token retention overhead:
        //  - Token store retention + page faults (~2.0 cyc/tok across all retained tokens, cf. wavefront.md unity store ~3 cyc/tok)
        //  - Stub table emission (~4 cyc/fn for 8B stub)
        //  - Per-executed-fn first-call trap + trampoline + per-fn encode flush + dual-map patch (~1500 cyc/exec_fn)
        //  - Per-executed-fn on-demand wf_structure_tile re-scan (struct_cyc_per_tok * tok_exec)
        //  - Repeat-call stub jmp (~1.5 cyc * (total_calls - n_exec)) for unpatched callsites (0 if callsites patched)
        const double oh_retain_ms = ((double)tok_total * 2.0 + (double)n_total * 4.0) / cyc_per_ms;
        const double oh_trap_ms = ((double)n_exec * 1500.0 + (double)tok_exec * struct_cyc_per_tok) / cyc_per_ms;
        const double oh_repeat_jmp_ms = (total_calls > n_exec ? (double)(total_calls - n_exec) * 1.5 : 0.0) / cyc_per_ms;
        const double oh_lazy_patched_ms = oh_retain_ms + oh_trap_ms;
        const double oh_lazy_stubjmp_ms = oh_retain_ms + oh_trap_ms + oh_repeat_jmp_ms;

        // Standalone (compile + link + run today vs lazy stubs with same linker/run;
        // note standalone also keeps link, though we also report compile-only speedup).
        const double net_save_standalone_ms = gross_save_be_ms - oh_lazy_patched_ms;
        const double net_save_nonat_ms = gross_save_be_nonat_ms - oh_lazy_patched_ms;
        const double today_total_ms = compile_cold_ms + link_ms + run_ms;
        const double proj_compile_only_ms = compile_cold_ms - net_save_standalone_ms;
        const double proj_standalone_ms = today_total_ms - net_save_standalone_ms;
        const double proj_standalone_nonat_ms = today_total_ms - net_save_nonat_ms;
        const double proj_standalone_stubjmp_ms = today_total_ms - (gross_save_be_ms - oh_lazy_stubjmp_ms);

        // Paired with #5255 direct-to-RAM JIT (eliminates link_ms and elf_stage_ms, adds oh_5255_ms).
        const double proj_5255_eager_ms = (compile_cold_ms - elf_stage_ms) + oh_5255_ms + run_ms;
        const double proj_5255_lazy_ms = (compile_cold_ms - elf_stage_ms - net_save_standalone_ms) + oh_5255_ms + run_ms;
        const double proj_5255_lazy_nonat_ms = (compile_cold_ms - elf_stage_ms - net_save_nonat_ms) + oh_5255_ms + run_ms;

        const double spd_compile_only = proj_compile_only_ms > 0.0 ? (compile_cold_ms / proj_compile_only_ms) : 0.0;
        const double spd_standalone = proj_standalone_ms > 0.0 ? (today_total_ms / proj_standalone_ms) : 0.0;
        const double spd_standalone_nonat = proj_standalone_nonat_ms > 0.0 ? (today_total_ms / proj_standalone_nonat_ms) : 0.0;
        const double spd_5255_eager = proj_5255_eager_ms > 0.0 ? (today_total_ms / proj_5255_eager_ms) : 0.0;
        const double spd_5255_lazy = proj_5255_lazy_ms > 0.0 ? (today_total_ms / proj_5255_lazy_ms) : 0.0;
        const double spd_5255_lazy_nonat = proj_5255_lazy_nonat_ms > 0.0 ? (today_total_ms / proj_5255_lazy_nonat_ms) : 0.0;
        const double spd_5288_over_5255 = proj_5255_lazy_ms > 0.0 ? (proj_5255_eager_ms / proj_5255_lazy_ms) : 0.0;
        const double spd_5288_over_5255_nonat = proj_5255_lazy_nonat_ms > 0.0 ? (proj_5255_eager_ms / proj_5255_lazy_nonat_ms) : 0.0;

        const double stub_text_bytes = (double)text_exec + (double)n_unexec * 8.0;
        const double pct_text_saved_net = text_total > 0u ? (100.0 * ((double)text_total - stub_text_bytes) / (double)text_total) : 0.0;

        if (tsv_row)
        {
            printf("%s\t%llu\t%llu\t%llu\t%llu\t%llu\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%llu\t%llu\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\n",
                   label,
                   (unsigned long long)n_total,
                   (unsigned long long)pruned_fns,
                   (unsigned long long)n_exec,
                   (unsigned long long)n_hot,
                   (unsigned long long)n_unexec,
                   pct_fn_unexec,
                   pct_text_unexec,
                   pct_be_unexec,
                   pct_perfn_be_unexec,
                   pct_be_unexec_nonat,
                   pct_tok_unexec,
                   (unsigned long long)text_total,
                   (unsigned long long)total_calls,
                   compile_cold_ms,
                   link_ms,
                   run_ms,
                   today_total_ms,
                   proj_standalone_ms,
                   spd_standalone,
                   spd_compile_only,
                   proj_5255_eager_ms,
                   proj_5255_lazy_ms,
                   spd_5255_lazy,
                   spd_5288_over_5255,
                   oh_lazy_patched_ms,
                   gross_save_be_ms);
        }
        else
        {
            printf("=== %s ===\n", label);
            printf("Functions: lowered=%llu (statically_pruned_4961=%llu, %llu toks) | exec>=1=%llu (%.2f%%) | hot>=10=%llu (%.2f%%) | never_exec=%llu (%.2f%%)\n",
                   (unsigned long long)n_total, (unsigned long long)pruned_fns, (unsigned long long)pruned_toks,
                   (unsigned long long)n_exec, pct_fn_exec,
                   (unsigned long long)n_hot, pct_fn_hot,
                   (unsigned long long)n_unexec, pct_fn_unexec);
            printf("Address-taken: total=%llu | unexec_addr_taken=%llu | unexec_non_at=%llu\n",
                   (unsigned long long)n_at_total, (unsigned long long)n_at_unexec, (unsigned long long)n_unexec_nonat);
            printf("Dynamic calls: total=%llu\n", (unsigned long long)total_calls);
            printf("Body tokens:   total=%llu | exec=%llu (%.2f%%) | unexec=%llu (%.2f%%) | non_at_unexec=%.2f%% | mops=%llu (unexec %.2f%%)\n",
                   (unsigned long long)tok_total, (unsigned long long)tok_exec, 100.0 - pct_tok_unexec,
                   (unsigned long long)tok_unexec, pct_tok_unexec,
                   tok_total > 0u ? (100.0 * (double)tok_unexec_nonat / (double)tok_total) : 0.0,
                   (unsigned long long)mops_total,
                   mops_total > 0u ? (100.0 * (double)mops_unexec / (double)mops_total) : 0.0);
            printf("Emitted .text: total=%llu B | exec=%llu B (%.2f%%) | unexec=%llu B (%.2f%%) | net_with_8B_stubs=%.2f%% saved | non_at_unexec=%.2f%%\n",
                   (unsigned long long)text_total, (unsigned long long)text_exec, 100.0 - pct_text_unexec,
                   (unsigned long long)text_unexec, pct_text_unexec, pct_text_saved_net, pct_text_unexec_nonat);
            printf("Compile rdtsc: FUNC_BODY=%llu (unexec %.2f%%) | tile_ENCODE=%llu (unexec %.2f%%) | FUNC_BODY+ENCODE=%llu (unexec %.2f%%) | perfn_cross_check=%.2f%% | non_at_unexec=%.2f%% | rdtscp_pair=%llu ticks\n",
                   (unsigned long long)body_total, pct_body_unexec,
                   (unsigned long long)enc_total, pct_enc_unexec,
                   (unsigned long long)be_total, pct_be_unexec,
                   pct_perfn_be_unexec, pct_be_unexec_nonat,
                   (unsigned long long)rdtscp_ovh);
            printf("Wall times today: compile=%.3f ms (warm=%.3f ms, f_eff=%.3f GHz, BE_stage=%.3f ms [%.1f%% of ref], ELF=%.3f ms) | link=%.3f ms | run=%.3f ms | TOTAL=%.3f ms\n",
                   compile_cold_ms, compile_warm_ms, freq_ghz, be_stage_ms,
                   perf_ref_mcyc > 0.0 ? (100.0 * (perf_body_mcyc + perf_enc_mcyc) / perf_ref_mcyc) : 0.0,
                   elf_stage_ms, link_ms, run_ms, today_total_ms);
            printf("Lazy overhead model: gross_BE_save=%.3f ms (non_at=%.3f ms) | retain+stub=%.3f ms | first_call_trap+struct=%.3f ms | unpatched_jmp=%.3f ms | net_save(patched)=%.3f ms\n",
                   gross_save_be_ms, gross_save_be_nonat_ms, oh_retain_ms, oh_trap_ms, oh_repeat_jmp_ms, net_save_standalone_ms);
            printf("Projections:\n");
            printf("  Compile-only (lazy):                 %.3f ms -> %.3f ms (%.3fx)\n", compile_cold_ms, proj_compile_only_ms, spd_compile_only);
            printf("  Standalone (compile+link+run):       %.3f ms -> %.3f ms (%.3fx) [non-AT eager: %.3f ms = %.3fx | stub-jmp: %.3f ms]\n",
                   today_total_ms, proj_standalone_ms, spd_standalone, proj_standalone_nonat_ms, spd_standalone_nonat, proj_standalone_stubjmp_ms);
            printf("  #5255 eager JIT alone (no #5288):    %.3f ms -> %.3f ms (%.3fx vs today)\n",
                   today_total_ms, proj_5255_eager_ms, spd_5255_eager);
            printf("  #5255 + #5288 lazy JIT (paired):     %.3f ms -> %.3f ms (%.3fx vs today | %.3fx incremental over #5255 eager)\n",
                   today_total_ms, proj_5255_lazy_ms, spd_5255_lazy, spd_5288_over_5255);
            printf("  #5255 + #5288 (non-AT eager safe):   %.3f ms -> %.3f ms (%.3fx vs today | %.3fx incremental over #5255 eager)\n",
                   today_total_ms, proj_5255_lazy_nonat_ms, spd_5255_lazy_nonat, spd_5288_over_5255_nonat);

            qsort(top_exec, ne_idx, sizeof(TopEntry), cmp_top_desc);
            qsort(top_unexec, nu_idx, sizeof(TopEntry), cmp_top_desc);
            printf("Top 5 executed functions by FUNC_BODY+ENCODE rdtsc:\n");
            for (uint32_t k = 0u; k < ne_idx && k < 5u; k += 1u)
            {
                const FnRow* const r = &g_fns[top_exec[k].gid];
                printf("  #%u %s:%s  exec=%llu  toks=%u  text=%u B  be_rdtsc=%llu (%.2f%%)\n",
                       k + 1u, r->unit, r->name, (unsigned long long)r->exec_count, r->body_tokens, r->text_bytes,
                       (unsigned long long)top_exec[k].key, be_total > 0u ? (100.0 * (double)top_exec[k].key / (double)be_total) : 0.0);
            }
            printf("Top 5 never-executed functions by FUNC_BODY+ENCODE rdtsc:\n");
            for (uint32_t k = 0u; k < nu_idx && k < 5u; k += 1u)
            {
                const FnRow* const r = &g_fns[top_unexec[k].gid];
                printf("  #%u %s:%s  at=%u  toks=%u  text=%u B  be_rdtsc=%llu (%.2f%%)\n",
                       k + 1u, r->unit, r->name, (unsigned)r->addr_taken, r->body_tokens, r->text_bytes,
                       (unsigned long long)top_unexec[k].key, be_total > 0u ? (100.0 * (double)top_unexec[k].key / (double)be_total) : 0.0);
            }
        }
        free(top_unexec);
        free(top_exec);
    }
    return rc;
}
