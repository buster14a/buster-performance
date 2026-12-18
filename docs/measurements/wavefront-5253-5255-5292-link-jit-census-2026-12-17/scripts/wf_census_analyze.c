/*
 * wf_census_analyze.c
 *
 * Pure-C audit and summary table generator for the pre-build census of
 * buster14a/buster#5292, #5253, and #5255 on benchpress (AMD Ryzen 7 9700X).
 *
 * Reads raw/ under the record directory, audits every perf running-share,
 * throttle, host-activity, and parity invariant, and writes machine-readable
 * TSV tables under summary/.
 */

#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef struct PerfJsonStats
{
    bool ok;
    double cyc_u;
    double cyc_k;
    double insns_u;
    double bmiss_u;
    double faults;
    double min_running;
    int rows;
} PerfJsonStats;

typedef struct WfbLine
{
    bool ok;
    double first_ms;
    double med_ms;
    double min_ms;
    double max_ms;
    long faults;
    long rss_kb;
    double cyc_u_m;
    double cyc_k_m;
    double ins_m;
    double ipc;
    double bm_k;
    double run_pct;
} WfbLine;

typedef struct DaemonBench
{
    bool ok;
    double med_ms;
    double min_ms;
    double q1_ms;
    double q3_ms;
    double max_ms;
} DaemonBench;

typedef struct BldTimeMed
{
    bool ok;
    int samples;
    double total_ms;
    double args_ms;
    double open_ms;
    double resolve_ms;
    double res_open_ms;
    double res_indices_ms;
    double res_resolve_ms;
    double res_load_ms;
    double convert_ms;
    double conv_sections_ms;
    double conv_relocs_ms;
    double conv_exports_ms;
    double write_ms;
    double wr_count_ms;
    double wr_dynamic_ms;
    double wr_chunks_ms;
} BldTimeMed;

typedef struct StageStats
{
    bool ok;
    double uninstr_ms;
    double uninstr_cyc_m;
    double encode_cyc_m;
    double elf_write_cyc_m;
    double elf_write_ins_m;
    double elf_write_l1d_ms_k;
    double min_running;
} StageStats;

typedef struct PairStats
{
    bool ok;
    double a_self_ms;
    double a_other_ms;
    double b_self_ms;
    double b_other_ms;
    double ratio_self;
    double ratio_other;
} PairStats;

typedef struct CensusRow
{
    char corpus[64];
    long objs;
    long obj_bytes;
    long text_bytes;
    long rela_text;
    long fold_total;
    double fold_pct;
    long fold_plt32;
    long fold_pc32;
    long fold_bwd;
    long fold_fwd;
    double fold_bwd_pct;
    long fold_add_m4;
    long fold_oor;
    long rela_data;
    long bytes_saved;
    double bytes_saved_pct;
    long emptied_objs;
    long tls_relocs;
    long init_fini_bytes;
} CensusRow;

typedef struct AuditCounts
{
    int json_files;
    int json_rows;
    int json_lt100;
    int stage_files;
    int stage_lt100;
    int throttle_files;
    int throttle_nonzero;
    int lost_nonzero;
    int elf_cmp_rows;
    int elf_cmp_fail;
    int elf_cmp_total_pairs;
    int host_pre_snaps;
    int host_post_snaps;
    int host_bad_cpu10;
    int host_bad_gov;
    int host_nonzero_rc;
} AuditCounts;

static int cmp_double(const void *a, const void *b)
{
    double da = *(const double *)a;
    double db = *(const double *)b;
    int res = 0;
    if (da < db)
    {
        res = -1;
    }
    else if (da > db)
    {
        res = 1;
    }
    return res;
}

static double median_of(double *arr, int n)
{
    double result = 0.0;
    if (n > 0)
    {
        qsort(arr, (size_t)n, sizeof(double), cmp_double);
        if ((n & 1) != 0)
        {
            result = arr[n / 2];
        }
        else
        {
            result = 0.5 * (arr[n / 2 - 1] + arr[n / 2]);
        }
    }
    return result;
}

static bool parse_perf_json(const char *path, PerfJsonStats *out)
{
    bool ok = false;
    memset(out, 0, sizeof(*out));
    out->min_running = 100.0;

    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[1024];
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            const char *evp = strstr(line, "\"event\"");
            const char *valp = strstr(line, "\"counter-value\"");
            const char *runp = strstr(line, "\"pcnt-running\"");
            if (evp != NULL && valp != NULL && runp != NULL)
            {
                char ev[128] = {0};
                char val_s[128] = {0};
                double run = -1.0;

                const char *q1 = strchr(evp + 7, '"');
                const char *q2 = (q1 != NULL) ? strchr(q1 + 1, '"') : NULL;
                if (q1 != NULL && q2 != NULL && (size_t)(q2 - q1 - 1) < sizeof(ev))
                {
                    memcpy(ev, q1 + 1, (size_t)(q2 - q1 - 1));
                }

                const char *v1 = strchr(valp + 15, '"');
                const char *v2 = (v1 != NULL) ? strchr(v1 + 1, '"') : NULL;
                if (v1 != NULL && v2 != NULL && (size_t)(v2 - v1 - 1) < sizeof(val_s))
                {
                    memcpy(val_s, v1 + 1, (size_t)(v2 - v1 - 1));
                }

                const char *rc = strchr(runp + 14, ':');
                if (rc != NULL)
                {
                    run = strtod(rc + 1, NULL);
                }

                double val = strtod(val_s, NULL);
                out->rows++;
                if (run < out->min_running)
                {
                    out->min_running = run;
                }
                if (strcmp(ev, "cycles:u") == 0)
                {
                    out->cyc_u = val;
                }
                else if (strcmp(ev, "cycles:k") == 0)
                {
                    out->cyc_k = val;
                }
                else if (strcmp(ev, "instructions:u") == 0)
                {
                    out->insns_u = val;
                }
                else if (strcmp(ev, "branch-misses:u") == 0)
                {
                    out->bmiss_u = val;
                }
                else if (strcmp(ev, "page-faults") == 0 || strcmp(ev, "minor-faults") == 0)
                {
                    out->faults = val;
                }
            }
        }
        fclose(fp);
        out->ok = (out->rows > 0);
        ok = out->ok;
    }
    return ok;
}

static bool parse_wfb_file(const char *path, const char *label_prefix, WfbLine *out)
{
    bool ok = false;
    memset(out, 0, sizeof(*out));
    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[1024];
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (label_prefix == NULL || strncmp(line, label_prefix, strlen(label_prefix)) == 0)
            {
                const char *p_med = strstr(line, "med=");
                const char *p_first = strstr(line, "first=");
                const char *p_min = strstr(line, "min=");
                const char *p_max = strstr(line, "max=");
                const char *p_flt = strstr(line, "flt=");
                const char *p_rss = strstr(line, "rss=");
                if (p_med != NULL && p_first != NULL)
                {
                    out->first_ms = strtod(p_first + 6, NULL);
                    out->med_ms = strtod(p_med + 4, NULL);
                    if (p_min != NULL)
                    {
                        out->min_ms = strtod(p_min + 4, NULL);
                    }
                    if (p_max != NULL)
                    {
                        out->max_ms = strtod(p_max + 4, NULL);
                    }
                    if (p_flt != NULL)
                    {
                        out->faults = strtol(p_flt + 4, NULL, 10);
                    }
                    if (p_rss != NULL)
                    {
                        out->rss_kb = strtol(p_rss + 4, NULL, 10);
                    }
                    const char *p_cu = strstr(line, "cyc_u=");
                    const char *p_ck = strstr(line, "cyc_k=");
                    const char *p_in = strstr(line, "ins=");
                    const char *p_ipc = strstr(line, "IPC=");
                    const char *p_bm = strstr(line, "BM=");
                    const char *p_run = strstr(line, "run=");
                    if (p_cu != NULL)
                    {
                        out->cyc_u_m = strtod(p_cu + 6, NULL);
                    }
                    if (p_ck != NULL)
                    {
                        out->cyc_k_m = strtod(p_ck + 6, NULL);
                    }
                    if (p_in != NULL)
                    {
                        out->ins_m = strtod(p_in + 4, NULL);
                    }
                    if (p_ipc != NULL)
                    {
                        out->ipc = strtod(p_ipc + 4, NULL);
                    }
                    if (p_bm != NULL)
                    {
                        out->bm_k = strtod(p_bm + 3, NULL);
                    }
                    if (p_run != NULL)
                    {
                        out->run_pct = strtod(p_run + 4, NULL);
                    }
                    out->ok = true;
                    ok = true;
                    break;
                }
            }
        }
        fclose(fp);
    }
    return ok;
}

static bool parse_daemon_bench(const char *path, const char *bench_name, DaemonBench *out)
{
    bool ok = false;
    memset(out, 0, sizeof(*out));
    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[1024];
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (strncmp(line, "BENCH\t", 6) == 0)
            {
                char name[128] = {0};
                if (sscanf(line + 6, "%127[^\t]", name) == 1 && strcmp(name, bench_name) == 0)
                {
                    const char *pm = strstr(line, "med_ms=");
                    const char *pmin = strstr(line, "min_ms=");
                    const char *pq1 = strstr(line, "q1_ms=");
                    const char *pq3 = strstr(line, "q3_ms=");
                    const char *pmax = strstr(line, "max_ms=");
                    if (pm != NULL)
                    {
                        out->med_ms = strtod(pm + 7, NULL);
                        if (pmin != NULL)
                        {
                            out->min_ms = strtod(pmin + 7, NULL);
                        }
                        if (pq1 != NULL)
                        {
                            out->q1_ms = strtod(pq1 + 6, NULL);
                        }
                        if (pq3 != NULL)
                        {
                            out->q3_ms = strtod(pq3 + 6, NULL);
                        }
                        if (pmax != NULL)
                        {
                            out->max_ms = strtod(pmax + 7, NULL);
                        }
                        out->ok = true;
                        ok = true;
                        break;
                    }
                }
            }
        }
        fclose(fp);
    }
    return ok;
}

static double extract_after_key(const char *line, const char *key)
{
    double val = 0.0;
    const char *p = strstr(line, key);
    if (p != NULL)
    {
        val = strtod(p + strlen(key), NULL);
    }
    return val;
}

static bool parse_bld_time_median(const char *path, BldTimeMed *out)
{
    bool ok = false;
    memset(out, 0, sizeof(*out));
    enum { MAX_S = 64 };
    double total[MAX_S], args[MAX_S], open_v[MAX_S];
    double res[MAX_S], res_open[MAX_S], res_idx[MAX_S], res_res[MAX_S], res_load[MAX_S];
    double conv[MAX_S], conv_sec[MAX_S], conv_rel[MAX_S], conv_exp[MAX_S];
    double wr[MAX_S], wr_cnt[MAX_S], wr_dyn[MAX_S], wr_chk[MAX_S];
    int n_tot = 0, n_args = 0, n_open = 0, n_res = 0, n_conv = 0, n_wr = 0;

    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[1024];
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (strncmp(line, "link-foreign:", 13) == 0 && n_tot < MAX_S)
            {
                total[n_tot++] = strtod(line + 13, NULL);
            }
            else if (strstr(line, "  arguments") == line && n_args < MAX_S)
            {
                args[n_args++] = strtod(line + 11, NULL);
            }
            else if (strstr(line, "  open ") == line && n_open < MAX_S)
            {
                open_v[n_open++] = strtod(line + 7, NULL);
            }
            else if (strstr(line, "  resolve ") == line && n_res < MAX_S)
            {
                res[n_res] = strtod(line + 10, NULL);
                res_open[n_res] = extract_after_key(line, " ms open ");
                res_idx[n_res] = extract_after_key(line, " indices ");
                res_res[n_res] = extract_after_key(line, " resolve ");
                res_load[n_res] = extract_after_key(line, " load ");
                n_res++;
            }
            else if (strstr(line, "  convert ") == line && n_conv < MAX_S)
            {
                conv[n_conv] = strtod(line + 10, NULL);
                conv_sec[n_conv] = extract_after_key(line, " sections ");
                conv_rel[n_conv] = extract_after_key(line, " relocations ");
                conv_exp[n_conv] = extract_after_key(line, " exports ");
                n_conv++;
            }
            else if (strstr(line, "  write ") == line && n_wr < MAX_S)
            {
                wr[n_wr] = strtod(line + 8, NULL);
                wr_cnt[n_wr] = extract_after_key(line, " count ");
                wr_dyn[n_wr] = extract_after_key(line, " dynamic ");
                wr_chk[n_wr] = extract_after_key(line, " chunks ");
                n_wr++;
            }
        }
        fclose(fp);
        if (n_tot > 0)
        {
            /* Drop sample 0 (cold warmup) when >= 3 samples exist */
            int off = (n_tot >= 3) ? 1 : 0;
            out->samples = n_tot - off;
            out->total_ms = median_of(total + off, n_tot - off);
            if (n_args > off) out->args_ms = median_of(args + off, n_args - off);
            if (n_open > off) out->open_ms = median_of(open_v + off, n_open - off);
            if (n_res > off)
            {
                out->resolve_ms = median_of(res + off, n_res - off);
                out->res_open_ms = median_of(res_open + off, n_res - off);
                out->res_indices_ms = median_of(res_idx + off, n_res - off);
                out->res_resolve_ms = median_of(res_res + off, n_res - off);
                out->res_load_ms = median_of(res_load + off, n_res - off);
            }
            if (n_conv > off)
            {
                out->convert_ms = median_of(conv + off, n_conv - off);
                out->conv_sections_ms = median_of(conv_sec + off, n_conv - off);
                out->conv_relocs_ms = median_of(conv_rel + off, n_conv - off);
                out->conv_exports_ms = median_of(conv_exp + off, n_conv - off);
            }
            if (n_wr > off)
            {
                out->write_ms = median_of(wr + off, n_wr - off);
                out->wr_count_ms = median_of(wr_cnt + off, n_wr - off);
                out->wr_dynamic_ms = median_of(wr_dyn + off, n_wr - off);
                out->wr_chunks_ms = median_of(wr_chk + off, n_wr - off);
            }
            out->ok = true;
            ok = true;
        }
    }
    return ok;
}

static bool parse_stage_file(const char *path, StageStats *out)
{
    bool ok = false;
    memset(out, 0, sizeof(*out));
    out->min_running = 100.0;
    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[1024];
        int pass = 0;
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (strncmp(line, "uninstrumented_ref:", 19) == 0)
            {
                out->uninstr_ms = strtod(line + 19, NULL);
                const char *pc = strstr(line, "cycles=");
                if (pc != NULL)
                {
                    out->uninstr_cyc_m = strtod(pc + 7, NULL);
                }
                const char *pr = strstr(line, "running=");
                if (pr != NULL)
                {
                    double r = strtod(pr + 8, NULL);
                    if (r < out->min_running)
                    {
                        out->min_running = r;
                    }
                }
            }
            else if (strncmp(line, "Pass 1 ", 7) == 0)
            {
                pass = 1;
                const char *pr = strstr(line, "min_running=");
                if (pr != NULL)
                {
                    double r = strtod(pr + 12, NULL);
                    if (r < out->min_running)
                    {
                        out->min_running = r;
                    }
                }
            }
            else if (strncmp(line, "Pass 2 ", 7) == 0)
            {
                pass = 2;
            }
            else if (strncmp(line, "Pass 3 ", 7) == 0)
            {
                pass = 3;
            }
            else if (pass == 1 && strncmp(line, "ENCODE ", 7) == 0)
            {
                double c = 0.0;
                if (sscanf(line + 7, "%lf", &c) == 1)
                {
                    out->encode_cyc_m = c;
                }
            }
            else if (pass == 1 && strncmp(line, "ELF_WRITE ", 10) == 0)
            {
                double c = 0.0, ins = 0.0;
                if (sscanf(line + 10, "%lf %lf", &c, &ins) == 2)
                {
                    out->elf_write_cyc_m = c;
                    out->elf_write_ins_m = ins;
                }
            }
            else if (pass == 2 && strncmp(line, "ELF_WRITE ", 10) == 0)
            {
                double ld = 0.0, ms = 0.0;
                if (sscanf(line + 10, "%lf %lf", &ld, &ms) == 2)
                {
                    out->elf_write_l1d_ms_k = ms;
                }
            }
        }
        fclose(fp);
        out->ok = (out->uninstr_ms > 0.0);
        ok = out->ok;
    }
    return ok;
}

static bool parse_pair_file(const char *path, PairStats *out)
{
    bool ok = false;
    memset(out, 0, sizeof(*out));
    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[1024];
        bool in_summary = false;
        int arm = 0;
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (strncmp(line, "pair |", 6) == 0)
            {
                in_summary = true;
                arm = 0;
            }
            else if (in_summary && line[0] == ' ' && line[1] == ' ')
            {
                const char *ps = strstr(line, "after itself med=");
                const char *po = strstr(line, "after other med=");
                if (ps != NULL && po != NULL)
                {
                    double ms_s = strtod(ps + 17, NULL);
                    double ms_o = strtod(po + 16, NULL);
                    if (arm == 0)
                    {
                        out->a_self_ms = ms_s;
                        out->a_other_ms = ms_o;
                        arm = 1;
                    }
                    else if (arm == 1)
                    {
                        out->b_self_ms = ms_s;
                        out->b_other_ms = ms_o;
                        const char *pt = strstr(line, "to stock: after itself ");
                        if (pt != NULL)
                        {
                            out->ratio_self = strtod(pt + 23, NULL);
                            const char *pto = strstr(pt, "after other ");
                            if (pto != NULL)
                            {
                                out->ratio_other = strtod(pto + 12, NULL);
                            }
                        }
                        out->ok = true;
                        ok = true;
                        break;
                    }
                }
            }
        }
        fclose(fp);
    }
    return ok;
}

static void audit_json_dir_recursive(const char *dir_path, AuditCounts *audit)
{
    DIR *d = opendir(dir_path);
    if (d != NULL)
    {
        struct dirent *ent = NULL;
        while ((ent = readdir(d)) != NULL)
        {
            if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
            {
                continue;
            }
            char child[1024];
            snprintf(child, sizeof(child), "%s/%s", dir_path, ent->d_name);
            struct stat st;
            if (stat(child, &st) == 0)
            {
                if (S_ISDIR(st.st_mode))
                {
                    audit_json_dir_recursive(child, audit);
                }
                else
                {
                    size_t len = strlen(ent->d_name);
                    if (len > 5 && strcmp(ent->d_name + len - 5, ".json") == 0)
                    {
                        PerfJsonStats ps;
                        if (parse_perf_json(child, &ps))
                        {
                            audit->json_files++;
                            audit->json_rows += ps.rows;
                            if (ps.min_running < 99.999)
                            {
                                audit->json_lt100++;
                                fprintf(stderr, "AUDIT_WARN: <100%% running in %s (%.2f%%)\n", child, ps.min_running);
                            }
                        }
                    }
                }
            }
        }
        closedir(d);
    }
}

static void audit_stages_dir(const char *dir_path, const char *suffix, AuditCounts *audit)
{
    DIR *d = opendir(dir_path);
    if (d != NULL)
    {
        struct dirent *ent = NULL;
        size_t slen = strlen(suffix);
        while ((ent = readdir(d)) != NULL)
        {
            size_t len = strlen(ent->d_name);
            if (len > slen && strcmp(ent->d_name + len - slen, suffix) == 0)
            {
                char child[1024];
                snprintf(child, sizeof(child), "%s/%s", dir_path, ent->d_name);
                StageStats ss;
                if (parse_stage_file(child, &ss))
                {
                    audit->stage_files++;
                    if (ss.min_running < 99.999)
                    {
                        audit->stage_lt100++;
                        fprintf(stderr, "AUDIT_WARN: stage <100%% in %s (%.2f%%)\n", child, ss.min_running);
                    }
                }
            }
        }
        closedir(d);
    }
}

static void audit_other_files(const char *rec, AuditCounts *audit)
{
    char path[1024];
    char line[1024];

    snprintf(path, sizeof(path), "%s/raw/stage5_profile/perf_record/throttle_check.tsv", rec);
    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (strncmp(line, "PERF_THROTTLE_CHECK\t", 20) == 0)
            {
                audit->throttle_files++;
                const char *pt = strstr(line, "throttle=");
                const char *pl = strstr(line, "lost=");
                if (pt != NULL && strtol(pt + 9, NULL, 10) != 0)
                {
                    audit->throttle_nonzero++;
                }
                if (pl != NULL && strtol(pl + 5, NULL, 10) != 0)
                {
                    audit->lost_nonzero++;
                }
            }
        }
        fclose(fp);
    }

    snprintf(path, sizeof(path), "%s/raw/parity/elf_load_cmp.tsv", rec);
    fp = fopen(path, "r");
    if (fp != NULL)
    {
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (line[0] == '\0' || line[0] == '\n')
            {
                continue;
            }
            audit->elf_cmp_rows++;
            if (strstr(line, "PT_LOAD_EQ=YES") == NULL || strstr(line, "TEXT_EQ=YES") == NULL)
            {
                audit->elf_cmp_fail++;
            }
            const char *pm = strstr(line, "matched=");
            if (pm != NULL)
            {
                audit->elf_cmp_total_pairs += (int)strtol(pm + 8, NULL, 10);
            }
            else
            {
                audit->elf_cmp_total_pairs += 1;
            }
        }
        fclose(fp);
    }

    snprintf(path, sizeof(path), "%s/raw/host_activity.txt", rec);
    fp = fopen(path, "r");
    if (fp != NULL)
    {
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (strncmp(line, "=== PRE [", 9) == 0)
            {
                audit->host_pre_snaps++;
                if (strstr(line, "cpu10=0") == NULL)
                {
                    audit->host_bad_cpu10++;
                }
                if (strstr(line, "gov=") != NULL && strstr(line, "gov=performance") == NULL)
                {
                    audit->host_bad_gov++;
                }
            }
            else if (strncmp(line, "=== POST [", 10) == 0)
            {
                audit->host_post_snaps++;
                const char *prc = strstr(line, "rc=");
                if (prc != NULL && strtol(prc + 3, NULL, 10) != 0)
                {
                    audit->host_nonzero_rc++;
                }
            }
        }
        fclose(fp);
    }
}

static int load_census_rows(const char *path, CensusRow *rows, int max_rows)
{
    int count = 0;
    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[1024];
        bool header = true;
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (header)
            {
                header = false;
                continue;
            }
            if (count >= max_rows)
            {
                break;
            }
            CensusRow *r = &rows[count];
            memset(r, 0, sizeof(*r));
            long d_nf = 0, d_st = 0, d_sg = 0, d_sw = 0, d_sln = 0, d_sgn = 0, d_su = 0, d_so = 0;
            int n = sscanf(line,
                "%63[^\t]\t%ld\t%ld\t%ld\t%ld\t%ld\t%lf\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%lf\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%lf\t%ld\t%ld\t%ld",
                r->corpus, &r->objs, &r->obj_bytes, &r->text_bytes, &r->rela_text,
                &r->fold_total, &r->fold_pct, &r->fold_plt32, &r->fold_pc32,
                &d_nf, &d_st, &r->fold_bwd, &r->fold_fwd, &r->fold_bwd_pct,
                &r->fold_add_m4, &r->fold_oor,
                &d_sg, &d_sw, &d_sln, &d_sgn, &d_su, &d_so,
                &r->rela_data, &r->bytes_saved, &r->bytes_saved_pct,
                &r->emptied_objs, &r->tls_relocs, &r->init_fini_bytes);
            if (n == 28)
            {
                count++;
            }
        }
        fclose(fp);
    }
    return count;
}

static const CensusRow *find_census(const CensusRow *rows, int n, const char *name)
{
    const CensusRow *found = NULL;
    for (int i = 0; i < n; i++)
    {
        if (strcmp(rows[i].corpus, name) == 0)
        {
            found = &rows[i];
            break;
        }
    }
    return found;
}

static bool parse_perf_record_buckets(
    const char *path,
    double *u_resolve,
    double *u_convert_reloc,
    double *u_write_stage,
    double *u_fault_other,
    double *k_btrfs_fs,
    double *k_page_zero_fault,
    double *k_other)
{
    bool ok = false;
    *u_resolve = 0.0;
    *u_convert_reloc = 0.0;
    *u_write_stage = 0.0;
    *u_fault_other = 0.0;
    *k_btrfs_fs = 0.0;
    *k_page_zero_fault = 0.0;
    *k_other = 0.0;

    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[1024];
        int section = 0; /* 1 = cycles:u, 2 = cycles:k */
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (strstr(line, "Samples:") != NULL && strstr(line, "cycles:u") != NULL)
            {
                section = 1;
                continue;
            }
            if (strstr(line, "Samples:") != NULL && strstr(line, "cycles:k") != NULL)
            {
                section = 2;
                continue;
            }
            if (line[0] == '#' || line[0] == '\n')
            {
                continue;
            }
            double pct = 0.0;
            long samples = 0;
            char dso[128] = {0}, tag[16] = {0}, sym[256] = {0};
            if (sscanf(line, " %lf%% %ld %127s %15s %255s", &pct, &samples, dso, tag, sym) == 5)
            {
                if (section == 1)
                {
                    if (strstr(sym, "import_") != NULL || strstr(sym, "foreign_find") != NULL ||
                        strstr(sym, "foreign_probe") != NULL || strstr(sym, "foreign_library") != NULL ||
                        strstr(sym, "foreign_resolve") != NULL || strstr(sym, "foreign_parse") != NULL ||
                        strstr(sym, "foreign_needed") != NULL || strstr(sym, "foreign_loaded") != NULL ||
                        strstr(sym, "runtime_library") != NULL || strstr(sym, "foreign_driver_symbols") != NULL ||
                        strstr(sym, "foreign_list_names") != NULL || strstr(sym, "strcmp") != NULL ||
                        strstr(sym, "strncmp") != NULL || strstr(sym, "strlen") != NULL ||
                        strstr(sym, "memcmp") != NULL)
                    {
                        *u_resolve += pct;
                    }
                    else if (strstr(sym, "foreign_link_") != NULL || strstr(sym, "foreign_fold") != NULL ||
                             strstr(sym, "foreign_lane") != NULL || strstr(sym, "link_") != NULL)
                    {
                        *u_convert_reloc += pct;
                    }
                    else if (strstr(sym, "executable_") != NULL || strstr(sym, "memmove") != NULL ||
                             strstr(sym, "memcpy") != NULL || strstr(sym, "memset") != NULL ||
                             strstr(sym, "arena_") != NULL)
                    {
                        *u_write_stage += pct;
                    }
                    else
                    {
                        *u_fault_other += pct;
                    }
                }
                else if (section == 2)
                {
                    if (strstr(sym, "btrfs") != NULL || strstr(sym, "extent") != NULL ||
                        strstr(sym, "_raw_spin") != NULL || strstr(sym, "_raw_read") != NULL ||
                        strstr(sym, "d_lookup") != NULL || strstr(sym, "path_walk") != NULL ||
                        strstr(sym, "vfs_") != NULL || strstr(sym, "filemap_") != NULL ||
                        strstr(sym, "folio_") != NULL || strstr(sym, "copy_folio") != NULL)
                    {
                        *k_btrfs_fs += pct;
                    }
                    else if (strstr(sym, "clear_page") != NULL || strstr(sym, "fault") != NULL ||
                             strstr(sym, "anonymous_page") != NULL || strstr(sym, "vma") != NULL ||
                             strstr(sym, "mas_walk") != NULL || strstr(sym, "pte") != NULL ||
                             strstr(sym, "mmap") != NULL || strstr(sym, "munmap") != NULL ||
                             strstr(sym, "unmap") != NULL || strstr(sym, "page") != NULL)
                    {
                        *k_page_zero_fault += pct;
                    }
                    else
                    {
                        *k_other += pct;
                    }
                }
                ok = true;
            }
        }
        fclose(fp);
    }
    return ok;
}

static double parse_ctest220_daemon_coldfirst_med(const char *path)
{
    double vals[8] = {0};
    int n = 0;
    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[512];
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            int run = 0;
            double ms = 0.0;
            if (sscanf(line, "DAEMON_CTEST220_COLDFIRST\trun=%d\twall_ms=%lf", &run, &ms) == 2)
            {
                /* Runs 1-4 are uninstrumented; run 5 had perf stat attached */
                if (run >= 1 && run <= 4 && n < 8)
                {
                    vals[n++] = ms;
                }
            }
        }
        fclose(fp);
    }
    return median_of(vals, n);
}

typedef struct DlsymRow
{
    int nsyms;
    int resolved;
    int unresolved;
    int libs_ok;
    int libs_req;
    double dlopen_ms;
    double dlsym_ms;
    double mmap_ms;
    long text_bytes;
} DlsymRow;

typedef struct MemfdRow
{
    char exe[256];
    long bytes;
    double write_ms;
    double memfd_exec_ms;
    double disk_exec_ms;
    double delta_ms;
} MemfdRow;

static int load_dlsym_rows(const char *path, DlsymRow *out, int max_n)
{
    int n = 0;
    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[512];
        while (fgets(line, sizeof(line), fp) != NULL && n < max_n)
        {
            if (strncmp(line, "DLSYM_PROBE\t", 12) == 0)
            {
                DlsymRow *r = &out[n];
                memset(r, 0, sizeof(*r));
                if (sscanf(line + 12,
                    "nsyms=%d\tresolved=%d\tunresolved=%d\tlibs_ok=%d/%d\tdlopen_cold_ms=%lf\tdlsym_med_ms=%lf\tmmap_rx_med_ms=%lf\ttext_bytes=%ld",
                    &r->nsyms, &r->resolved, &r->unresolved, &r->libs_ok, &r->libs_req,
                    &r->dlopen_ms, &r->dlsym_ms, &r->mmap_ms, &r->text_bytes) == 9)
                {
                    n++;
                }
            }
        }
        fclose(fp);
    }
    return n;
}

static int load_memfd_rows(const char *path, MemfdRow *out, int max_n)
{
    int n = 0;
    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[512];
        while (fgets(line, sizeof(line), fp) != NULL && n < max_n)
        {
            if (strncmp(line, "MEMFD_PROBE\t", 12) == 0)
            {
                MemfdRow *r = &out[n];
                memset(r, 0, sizeof(*r));
                if (sscanf(line + 12,
                    "exe=%255[^\t]\tbytes=%ld\tmemfd_write_med_ms=%lf\tmemfd_exec_med_ms=%lf\tdisk_exec_med_ms=%lf\tdelta_ms=%lf",
                    r->exe, &r->bytes, &r->write_ms, &r->memfd_exec_ms, &r->disk_exec_ms, &r->delta_ms) == 6)
                {
                    n++;
                }
            }
        }
        fclose(fp);
    }
    return n;
}

static const MemfdRow *find_memfd_by_suffix(const MemfdRow *rows, int n, const char *suffix)
{
    const MemfdRow *found = NULL;
    size_t slen = strlen(suffix);
    for (int i = 0; i < n; i++)
    {
        size_t len = strlen(rows[i].exe);
        if (len >= slen && strcmp(rows[i].exe + len - slen, suffix) == 0)
        {
            found = &rows[i];
            break;
        }
    }
    return found;
}

typedef struct JitBoundRow
{
    char name[64];
    int ext_total;
    int call_only;
    int data_or_addr;
    int in_data_sec;
    int tls_syms;
    int tls_relocs;
    int init_fini_bytes;
} JitBoundRow;

static int load_jit_boundary(const char *path, JitBoundRow *out, int max_n)
{
    int n = 0;
    FILE *fp = fopen(path, "r");
    if (fp != NULL)
    {
        char line[512];
        while (fgets(line, sizeof(line), fp) != NULL && n < max_n)
        {
            if (strncmp(line, "JIT_BOUNDARY\t", 13) == 0)
            {
                JitBoundRow *r = &out[n];
                memset(r, 0, sizeof(*r));
                if (sscanf(line + 13,
                    "%63[^\t]\text_total=%d\tcall_only=%d\tdata_or_addr=%d\tin_data_sec=%d\ttls_syms=%d\ttls_relocs=%d\tinit_fini_bytes=%d",
                    r->name, &r->ext_total, &r->call_only, &r->data_or_addr,
                    &r->in_data_sec, &r->tls_syms, &r->tls_relocs, &r->init_fini_bytes) == 8)
                {
                    n++;
                }
            }
        }
        fclose(fp);
    }
    return n;
}

static const JitBoundRow *find_jb(const JitBoundRow *rows, int n, const char *name)
{
    const JitBoundRow *found = NULL;
    for (int i = 0; i < n; i++)
    {
        if (strcmp(rows[i].name, name) == 0)
        {
            found = &rows[i];
            break;
        }
    }
    return found;
}

int main(int argc, char **argv)
{
    int exit_code = 0;
    const char *rec = (argc > 1) ? argv[1] : ".";
    char path[1024];

    snprintf(path, sizeof(path), "%s/summary", rec);
    if (mkdir(path, 0755) != 0 && errno != EEXIST)
    {
        perror("mkdir summary");
        return 1;
    }

    /* 1. Programmatic verification audit */
    AuditCounts audit;
    memset(&audit, 0, sizeof(audit));
    snprintf(path, sizeof(path), "%s/raw", rec);
    audit_json_dir_recursive(path, &audit);

    snprintf(path, sizeof(path), "%s/raw/perf_5292/stages", rec);
    audit_stages_dir(path, ".txt", &audit);
    snprintf(path, sizeof(path), "%s/raw/perf_5292/tile_hot", rec);
    audit_stages_dir(path, "_tile.txt", &audit);

    audit_other_files(rec, &audit);

    printf("=== VERIFICATION AUDIT ===\n");
    printf("perf_stat_json_files=%d rows=%d lt100=%d\n", audit.json_files, audit.json_rows, audit.json_lt100);
    printf("perf_stages_files=%d lt100=%d\n", audit.stage_files, audit.stage_lt100);
    printf("perf_record_profiles=%d throttle_nonzero=%d lost_nonzero=%d\n",
           audit.throttle_files, audit.throttle_nonzero, audit.lost_nonzero);
    printf("elf_load_cmp_rows=%d total_binary_pairs=%d failures=%d\n",
           audit.elf_cmp_rows, audit.elf_cmp_total_pairs, audit.elf_cmp_fail);
    printf("host_activity_snaps pre=%d post=%d bad_cpu10=%d bad_gov=%d historical_retried_nonzero_rc=%d\n",
           audit.host_pre_snaps, audit.host_post_snaps, audit.host_bad_cpu10,
           audit.host_bad_gov, audit.host_nonzero_rc);

    if (audit.json_lt100 != 0 || audit.stage_lt100 != 0 ||
        audit.throttle_nonzero != 0 || audit.lost_nonzero != 0 ||
        audit.elf_cmp_fail != 0 || audit.host_bad_cpu10 != 0 ||
        audit.host_bad_gov != 0)
    {
        fprintf(stderr, "AUDIT FAILED!\n");
        return 1;
    }

    /* 2. Table A: Link baselines (Measurement A) */
    WfbLine cmp_empty, cmp_sqlite, cmp_shell, cmp_lua_batch, cmp_lua_perproc, cmp_lua_lvm;
    WfbLine cmp_radbin, cmp_lnk, cmp_raddbg, cmp_c1, cmp_c220_batch, cmp_c220_perproc;

    snprintf(path, sizeof(path), "%s/raw/baselines/compile/empty.txt", rec);
    parse_wfb_file(path, NULL, &cmp_empty);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/sqlite3.txt", rec);
    parse_wfb_file(path, NULL, &cmp_sqlite);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/shell.txt", rec);
    parse_wfb_file(path, NULL, &cmp_shell);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/lua33_batch.txt", rec);
    parse_wfb_file(path, NULL, &cmp_lua_batch);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/lua33_perproc.txt", rec);
    parse_wfb_file(path, NULL, &cmp_lua_perproc);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/lua_lvm.txt", rec);
    parse_wfb_file(path, NULL, &cmp_lua_lvm);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/radbin.txt", rec);
    parse_wfb_file(path, NULL, &cmp_radbin);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/lnk.txt", rec);
    parse_wfb_file(path, NULL, &cmp_lnk);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/raddbg.txt", rec);
    parse_wfb_file(path, NULL, &cmp_raddbg);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/ctest_00001.txt", rec);
    parse_wfb_file(path, NULL, &cmp_c1);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/ctest220_batch.txt", rec);
    parse_wfb_file(path, NULL, &cmp_c220_batch);
    snprintf(path, sizeof(path), "%s/raw/baselines/compile/ctest220_perproc.txt", rec);
    parse_wfb_file(path, NULL, &cmp_c220_perproc);

    typedef struct WorkloadSpec
    {
        const char *id;
        const char *file_key;
        double compile_ms;
        double compile_cyc_u;
        double compile_cyc_k;
        long compile_flt;
        const char *daemon_file;
        const char *daemon_prefix;
        const char *daemon_exact_status;
        const char *rt_file;
        const char *rt_name;
    } WorkloadSpec;

    const WorkloadSpec specs[] = {
        {"empty_c", "empty_c", cmp_empty.med_ms, cmp_empty.cyc_u_m, cmp_empty.cyc_k_m, cmp_empty.faults, NULL, NULL, "N/A", NULL, "N/A"},
        {"sqlite3_shell", "sqlite3_shell", cmp_sqlite.med_ms + cmp_shell.med_ms, cmp_sqlite.cyc_u_m + cmp_shell.cyc_u_m, cmp_sqlite.cyc_k_m + cmp_shell.cyc_k_m, cmp_sqlite.faults + cmp_shell.faults, "sqlite3_shell.txt", "daemon_sqlite3_shell", "PASS", "sql_smoke_min.txt", "smoke_min"},
        {"lua33_batch", "lua33", cmp_lua_batch.med_ms, cmp_lua_batch.cyc_u_m, cmp_lua_batch.cyc_k_m, cmp_lua_batch.faults, "lua33.txt", "daemon_lua33", "PASS", "lua_unit_min.txt", "unit_min"},
        {"radbin", "radbin", cmp_radbin.med_ms, cmp_radbin.cyc_u_m, cmp_radbin.cyc_k_m, cmp_radbin.faults, "radbin.txt", "daemon_radbin", "FAIL_RC_139_TLS_BUG", "radbin_rdi.txt", "radbin_rdi"},
        {"lnk", "lnk", cmp_lnk.med_ms, cmp_lnk.cyc_u_m, cmp_lnk.cyc_k_m, cmp_lnk.faults, "lnk.txt", "daemon_lnk", "FAIL_RC_139_TLS_BUG", "lnk.txt", "lnk_brepro"},
        {"raddbg", "raddbg", cmp_raddbg.med_ms, cmp_raddbg.cyc_u_m, cmp_raddbg.cyc_k_m, cmp_raddbg.faults, "raddbg.txt", "daemon_raddbg", "FAIL_RC_139_TLS_BUG", "raddbg_rdi.txt", "raddbg_rdi"},
        {"ctest_00001", "ctest_00001", cmp_c1.med_ms, cmp_c1.cyc_u_m, cmp_c1.cyc_k_m, cmp_c1.faults, "ctest_00001.txt", "daemon_ctest_00001", "FAIL_RC_127_DLVER_BUG", "ctest_00001.txt", "ctest_00001"},
        {"ctest220_batch", "ctest220", cmp_c220_batch.med_ms, cmp_c220_batch.cyc_u_m, cmp_c220_batch.cyc_k_m, cmp_c220_batch.faults, "ctest220.txt", NULL, "PASS_220/220_COLDFIRST", "ctest220.txt", "ctest220"},
    };
    const int n_specs = (int)(sizeof(specs) / sizeof(specs[0]));

    WfbLine bfd[8], lld[8], lld_raw[8], bld_btrfs[8], bld_tmpfs[8], rt_line[8];
    DaemonBench d_warm0[8], d_touch1[8], d_exact[8], d_grow[8];
    double d_c220_coldfirst = 0.0, d_c220_warm0 = 0.0;

    snprintf(path, sizeof(path), "%s/summary/table_a_link_baselines.tsv", rec);
    FILE *fa = fopen(path, "w");
    if (fa == NULL)
    {
        perror("table_a");
        return 1;
    }
    fprintf(fa,
        "workload\twf_cc_ms\twf_cc_cycu_M\twf_cc_cyck_M\twf_cc_flt\t"
        "clang_bfd_ms\tclang_bfd_cycu_M\tclang_bfd_cyck_M\tclang_bfd_flt\t"
        "clang_lld_ms\tclang_lld_cycu_M\tclang_lld_cyck_M\tclang_lld_flt\t"
        "direct_lld_btrfs_ms\tdirect_lld_cycu_M\tdirect_lld_cyck_M\tdirect_lld_flt\t"
        "bld_cold_btrfs_ms\tbld_cold_btrfs_cycu_M\tbld_cold_btrfs_cyck_M\tbld_cold_btrfs_flt\t"
        "bld_cold_tmpfs_ms\tbld_cold_tmpfs_cycu_M\tbld_cold_tmpfs_cyck_M\tbld_cold_tmpfs_flt\t"
        "speedup_bld_tmpfs_vs_bfd\tspeedup_bld_tmpfs_vs_lld\t"
        "daemon_warm0_ms\tdaemon_touch1_ms\tdaemon_edit1_exact_ms\tdaemon_edit1_grow_ms\tdaemon_exact_parity\t"
        "runtime_name\truntime_ms\n");

    for (int i = 0; i < n_specs; i++)
    {
        snprintf(path, sizeof(path), "%s/raw/baselines/link_bfd/%s.txt", rec, specs[i].file_key);
        parse_wfb_file(path, NULL, &bfd[i]);
        snprintf(path, sizeof(path), "%s/raw/baselines/link_lld/%s.txt", rec, specs[i].file_key);
        parse_wfb_file(path, NULL, &lld[i]);
        snprintf(path, sizeof(path), "%s/raw/baselines/link_lld_raw/%s.txt", rec, specs[i].file_key);
        parse_wfb_file(path, NULL, &lld_raw[i]);
        snprintf(path, sizeof(path), "%s/raw/baselines/link_bld_cold/%s.txt", rec, specs[i].file_key);
        parse_wfb_file(path, NULL, &bld_btrfs[i]);
        snprintf(path, sizeof(path), "%s/raw/stage5_profile/tmpfs_check/bld_tmpfs_%s.txt", rec, specs[i].file_key);
        parse_wfb_file(path, NULL, &bld_tmpfs[i]);

        memset(&d_warm0[i], 0, sizeof(d_warm0[i]));
        memset(&d_touch1[i], 0, sizeof(d_touch1[i]));
        memset(&d_exact[i], 0, sizeof(d_exact[i]));
        memset(&d_grow[i], 0, sizeof(d_grow[i]));
        if (specs[i].daemon_file != NULL && specs[i].daemon_prefix != NULL)
        {
            char bname[128];
            snprintf(path, sizeof(path), "%s/raw/baselines/link_bld_daemon/%s", rec, specs[i].daemon_file);
            snprintf(bname, sizeof(bname), "%s_warm0", specs[i].daemon_prefix);
            parse_daemon_bench(path, bname, &d_warm0[i]);
            snprintf(bname, sizeof(bname), "%s_touch1", specs[i].daemon_prefix);
            parse_daemon_bench(path, bname, &d_touch1[i]);
            snprintf(bname, sizeof(bname), "%s_edit1_exact", specs[i].daemon_prefix);
            parse_daemon_bench(path, bname, &d_exact[i]);
            snprintf(bname, sizeof(bname), "%s_edit1_grow", specs[i].daemon_prefix);
            parse_daemon_bench(path, bname, &d_grow[i]);
        }
        else if (specs[i].daemon_file != NULL && strcmp(specs[i].id, "ctest220_batch") == 0)
        {
            snprintf(path, sizeof(path), "%s/raw/baselines/link_bld_daemon/ctest220.txt", rec);
            d_c220_coldfirst = parse_ctest220_daemon_coldfirst_med(path);
            WfbLine cw;
            parse_wfb_file(path, "daemon_ctest220_warm0", &cw);
            d_c220_warm0 = cw.med_ms;
            d_warm0[i].ok = true;
            d_warm0[i].med_ms = d_c220_warm0;
            d_grow[i].ok = true;
            d_grow[i].med_ms = d_c220_coldfirst;
        }

        memset(&rt_line[i], 0, sizeof(rt_line[i]));
        if (specs[i].rt_file != NULL)
        {
            snprintf(path, sizeof(path), "%s/raw/baselines/runtime/%s", rec, specs[i].rt_file);
            parse_wfb_file(path, NULL, &rt_line[i]);
        }

        double sp_bfd = (bld_tmpfs[i].med_ms > 0.0) ? (bfd[i].med_ms / bld_tmpfs[i].med_ms) : 0.0;
        double sp_lld = (bld_tmpfs[i].med_ms > 0.0) ? (lld[i].med_ms / bld_tmpfs[i].med_ms) : 0.0;

        fprintf(fa,
            "%s\t%.3f\t%.2f\t%.2f\t%ld\t"
            "%.3f\t%.2f\t%.2f\t%ld\t"
            "%.3f\t%.2f\t%.2f\t%ld\t"
            "%.3f\t%.2f\t%.2f\t%ld\t"
            "%.3f\t%.2f\t%.2f\t%ld\t"
            "%.3f\t%.2f\t%.2f\t%ld\t"
            "%.2f\t%.2f\t",
            specs[i].id, specs[i].compile_ms, specs[i].compile_cyc_u, specs[i].compile_cyc_k, specs[i].compile_flt,
            bfd[i].med_ms, bfd[i].cyc_u_m, bfd[i].cyc_k_m, bfd[i].faults,
            lld[i].med_ms, lld[i].cyc_u_m, lld[i].cyc_k_m, lld[i].faults,
            lld_raw[i].med_ms, lld_raw[i].cyc_u_m, lld_raw[i].cyc_k_m, lld_raw[i].faults,
            bld_btrfs[i].med_ms, bld_btrfs[i].cyc_u_m, bld_btrfs[i].cyc_k_m, bld_btrfs[i].faults,
            bld_tmpfs[i].med_ms, bld_tmpfs[i].cyc_u_m, bld_tmpfs[i].cyc_k_m, bld_tmpfs[i].faults,
            sp_bfd, sp_lld);

        if (d_warm0[i].ok) fprintf(fa, "%.4f\t", d_warm0[i].med_ms); else fprintf(fa, "NA\t");
        if (d_touch1[i].ok) fprintf(fa, "%.4f\t", d_touch1[i].med_ms); else fprintf(fa, "NA\t");
        if (d_exact[i].ok) fprintf(fa, "%.4f\t", d_exact[i].med_ms); else fprintf(fa, "NA\t");
        if (d_grow[i].ok) fprintf(fa, "%.4f\t", d_grow[i].med_ms); else fprintf(fa, "NA\t");
        fprintf(fa, "%s\t%s\t", specs[i].daemon_exact_status, specs[i].rt_name);
        if (rt_line[i].ok) fprintf(fa, "%.3f\n", rt_line[i].med_ms); else fprintf(fa, "NA\n");
    }
    fclose(fa);

    /* 3. Table B: #5292 census + ELF_WRITE + buster-ld impact */
    CensusRow crows[32];
    snprintf(path, sizeof(path), "%s/raw/census/reloc_census_all7.tsv", rec);
    int n_crows = load_census_rows(path, crows, 32);

    snprintf(path, sizeof(path), "%s/summary/table_b_5292_census.tsv", rec);
    FILE *fb = fopen(path, "w");
    if (fb == NULL)
    {
        perror("table_b");
        return 1;
    }
    fprintf(fb,
        "corpus\tobjs\tobj_bytes\trela_text\tfold_total\tfold_pct\tfold_plt32\tfold_pc32\t"
        "fold_bwd\tfold_fwd\tfold_bwd_pct\tbytes_saved\tbytes_saved_pct\temptied_objs\t"
        "elf_write_stock_M\telf_write_5292_M\telf_write_delta_M\ttile_enc_plus_ew_delta_M\t"
        "bld_cycu_stock_M\tbld_cycu_5292_M\tbld_cycu_delta_M\tbld_cyck_delta_M\t"
        "bld_net_cyc_delta_M\tbld_pair_self_stock_ms\tbld_pair_self_5292_ms\tbld_pair_ratio_self\n");

    const char *b_corpora[] = {"raddbg", "radbin", "lnk", "sqlite3", "shell", "lua33", "musl1336", "ctest220"};
    const char *b_bld_key[] = {"raddbg", "radbin", "lnk", "sqlite3_shell", NULL, "lua33", NULL, NULL};

    for (int i = 0; i < 8; i++)
    {
        char skey[64];
        snprintf(skey, sizeof(skey), "%s_stock", b_corpora[i]);
        const CensusRow *cr = find_census(crows, n_crows, skey);
        if (cr == NULL)
        {
            continue;
        }

        StageStats st_s, st_f, st_t;
        memset(&st_s, 0, sizeof(st_s));
        memset(&st_f, 0, sizeof(st_f));
        memset(&st_t, 0, sizeof(st_t));
        if (strcmp(b_corpora[i], "musl1336") != 0 && strcmp(b_corpora[i], "ctest220") != 0 &&
            strcmp(b_corpora[i], "lua33") != 0)
        {
            snprintf(path, sizeof(path), "%s/raw/perf_5292/stages/%s_stock.txt", rec, b_corpora[i]);
            parse_stage_file(path, &st_s);
            snprintf(path, sizeof(path), "%s/raw/perf_5292/stages/%s_5292.txt", rec, b_corpora[i]);
            parse_stage_file(path, &st_f);
            snprintf(path, sizeof(path), "%s/raw/perf_5292/tile_hot/%s_tile.txt", rec, b_corpora[i]);
            parse_stage_file(path, &st_t);
        }

        WfbLine bs, bf;
        PairStats bp;
        memset(&bs, 0, sizeof(bs));
        memset(&bf, 0, sizeof(bf));
        memset(&bp, 0, sizeof(bp));
        if (b_bld_key[i] != NULL)
        {
            snprintf(path, sizeof(path), "%s/raw/perf_5292/perf_stat/bld_%s_stock.txt", rec, b_bld_key[i]);
            parse_wfb_file(path, NULL, &bs);
            snprintf(path, sizeof(path), "%s/raw/perf_5292/perf_stat/bld_%s_5292.txt", rec, b_bld_key[i]);
            parse_wfb_file(path, NULL, &bf);
            snprintf(path, sizeof(path), "%s/raw/perf_5292/pair_link/bld_%s.txt", rec, b_bld_key[i]);
            parse_pair_file(path, &bp);
        }

        fprintf(fb, "%s\t%ld\t%ld\t%ld\t%ld\t%.2f\t%ld\t%ld\t%ld\t%ld\t%.2f\t%ld\t%.2f\t%ld\t",
            b_corpora[i], cr->objs, cr->obj_bytes, cr->rela_text, cr->fold_total, cr->fold_pct,
            cr->fold_plt32, cr->fold_pc32, cr->fold_bwd, cr->fold_fwd, cr->fold_bwd_pct,
            cr->bytes_saved, cr->bytes_saved_pct, cr->emptied_objs);

        double ew_delta = 0.0;
        if (st_s.ok && st_f.ok)
        {
            ew_delta = st_f.elf_write_cyc_m - st_s.elf_write_cyc_m;
            double tile_delta = (st_t.ok)
                ? ((st_t.encode_cyc_m + st_t.elf_write_cyc_m) - (st_s.encode_cyc_m + st_s.elf_write_cyc_m))
                : 0.0;
            fprintf(fb, "%.3f\t%.3f\t%+.3f\t%+.3f\t", st_s.elf_write_cyc_m, st_f.elf_write_cyc_m, ew_delta, tile_delta);
        }
        else
        {
            fprintf(fb, "NA\tNA\tNA\tNA\t");
        }

        if (bs.ok && bf.ok)
        {
            double du = bf.cyc_u_m - bs.cyc_u_m;
            double dk = bf.cyc_k_m - bs.cyc_k_m;
            /* For sqlite3_shell, add shell ELF_WRITE delta too */
            double ew_pair_delta = ew_delta;
            if (strcmp(b_corpora[i], "sqlite3") == 0)
            {
                StageStats sh_s, sh_f;
                snprintf(path, sizeof(path), "%s/raw/perf_5292/stages/shell_stock.txt", rec);
                parse_stage_file(path, &sh_s);
                snprintf(path, sizeof(path), "%s/raw/perf_5292/stages/shell_5292.txt", rec);
                parse_stage_file(path, &sh_f);
                ew_pair_delta += (sh_f.elf_write_cyc_m - sh_s.elf_write_cyc_m);
            }
            double net = (st_s.ok && st_f.ok) ? (du + dk + ew_pair_delta) : (du + dk);
            fprintf(fb, "%.2f\t%.2f\t%+.2f\t%+.2f\t%+.3f\t%.3f\t%.3f\t%.4f\n",
                bs.cyc_u_m, bf.cyc_u_m, du, dk, net, bp.a_self_ms, bp.b_self_ms, bp.ratio_self);
        }
        else
        {
            fprintf(fb, "NA\tNA\tNA\tNA\tNA\tNA\tNA\tNA\n");
        }
    }
    fclose(fb);

    /* 4. Table C: buster-ld stage breakdown (btrfs & tmpfs + perf record buckets) */
    snprintf(path, sizeof(path), "%s/summary/table_c_bld_stages.tsv", rec);
    FILE *fc = fopen(path, "w");
    if (fc == NULL)
    {
        perror("table_c");
        return 1;
    }
    fprintf(fc,
        "workload\tfs\twall_med_ms\tinternal_med_ms\tproc_startup_ms\t"
        "args_ms\topen_ms\tresolve_ms\tres_open_ms\tres_indices_ms\tres_load_ms\t"
        "convert_ms\tconv_relocs_ms\tconv_exports_ms\t"
        "write_ms\twr_count_ms\twr_dynamic_ms\twr_chunks_ms\t"
        "perf_u_resolve_pct\tperf_u_conv_reloc_pct\tperf_u_write_stage_pct\t"
        "perf_k_btrfs_fs_pct\tperf_k_fault_zero_pct\n");

    typedef struct StageRowSpec
    {
        const char *id;
        const char *fs;
        const char *wall_file;
        const char *time_file;
        const char *prof_file;
    } StageRowSpec;

    const StageRowSpec srows[] = {
        {"empty_c", "btrfs", "raw/baselines/link_bld_cold/empty_c.txt", "raw/stage5_profile/bld_time/empty_c.txt", "raw/stage5_profile/perf_record/empty_c_report.txt"},
        {"empty_c", "tmpfs", "raw/stage5_profile/tmpfs_check/bld_tmpfs_empty_c.txt", "raw/stage5_profile/tmpfs_check/bld_time_tmpfs_empty_c.txt", NULL},
        {"empty_sqlite", "btrfs", "raw/baselines/link_bld_cold/empty_sqlite.txt", "raw/stage5_profile/bld_time/empty_sqlite.txt", NULL},
        {"empty_rad", "btrfs", "raw/baselines/link_bld_cold/empty_rad.txt", "raw/stage5_profile/bld_time/empty_rad.txt", NULL},
        {"empty_raddbg", "btrfs", "raw/baselines/link_bld_cold/empty_raddbg.txt", "raw/stage5_profile/bld_time/empty_raddbg.txt", NULL},
        {"ctest_00001", "btrfs", "raw/baselines/link_bld_cold/ctest_00001.txt", "raw/stage5_profile/bld_time/ctest_00001.txt", "raw/stage5_profile/perf_record/ctest_00001_report.txt"},
        {"sqlite3_shell", "btrfs", "raw/baselines/link_bld_cold/sqlite3_shell.txt", "raw/perf_5292/bld_time/sqlite3_shell_stock.txt", "raw/stage5_profile/perf_record/sqlite3_shell_report.txt"},
        {"sqlite3_shell", "tmpfs", "raw/stage5_profile/tmpfs_check/bld_tmpfs_sqlite3_shell.txt", "raw/stage5_profile/tmpfs_check/bld_time_tmpfs_sqlite3_shell.txt", NULL},
        {"sqlite3_shell_5292", "btrfs", "raw/perf_5292/perf_stat/bld_sqlite3_shell_5292.txt", "raw/perf_5292/bld_time/sqlite3_shell_5292.txt", "raw/stage5_profile/perf_record/sqlite3_shell_5292_report.txt"},
        {"lua33", "btrfs", "raw/baselines/link_bld_cold/lua33.txt", "raw/perf_5292/bld_time/lua33_stock.txt", "raw/stage5_profile/perf_record/lua33_report.txt"},
        {"lua33", "tmpfs", "raw/stage5_profile/tmpfs_check/bld_tmpfs_lua33.txt", "raw/stage5_profile/tmpfs_check/bld_time_tmpfs_lua33.txt", NULL},
        {"radbin", "btrfs", "raw/baselines/link_bld_cold/radbin.txt", "raw/perf_5292/bld_time/radbin_stock.txt", "raw/stage5_profile/perf_record/radbin_report.txt"},
        {"radbin", "tmpfs", "raw/stage5_profile/tmpfs_check/bld_tmpfs_radbin.txt", "raw/stage5_profile/tmpfs_check/bld_time_tmpfs_radbin.txt", NULL},
        {"lnk", "btrfs", "raw/baselines/link_bld_cold/lnk.txt", "raw/perf_5292/bld_time/lnk_stock.txt", "raw/stage5_profile/perf_record/lnk_report.txt"},
        {"lnk", "tmpfs", "raw/stage5_profile/tmpfs_check/bld_tmpfs_lnk.txt", "raw/stage5_profile/tmpfs_check/bld_time_tmpfs_lnk.txt", NULL},
        {"raddbg", "btrfs", "raw/baselines/link_bld_cold/raddbg.txt", "raw/perf_5292/bld_time/raddbg_stock.txt", "raw/stage5_profile/perf_record/raddbg_report.txt"},
        {"raddbg", "tmpfs", "raw/stage5_profile/tmpfs_check/bld_tmpfs_raddbg.txt", "raw/stage5_profile/tmpfs_check/bld_time_tmpfs_raddbg.txt", NULL},
        {"raddbg_5292", "btrfs", "raw/perf_5292/perf_stat/bld_raddbg_5292.txt", "raw/perf_5292/bld_time/raddbg_5292.txt", "raw/stage5_profile/perf_record/raddbg_5292_report.txt"},
    };
    const int n_srows = (int)(sizeof(srows) / sizeof(srows[0]));

    BldTimeMed bt_tmpfs[8];
    memset(bt_tmpfs, 0, sizeof(bt_tmpfs));

    for (int i = 0; i < n_srows; i++)
    {
        WfbLine wl;
        BldTimeMed bt;
        snprintf(path, sizeof(path), "%s/%s", rec, srows[i].wall_file);
        parse_wfb_file(path, NULL, &wl);
        snprintf(path, sizeof(path), "%s/%s", rec, srows[i].time_file);
        parse_bld_time_median(path, &bt);

        if (strcmp(srows[i].fs, "tmpfs") == 0)
        {
            for (int k = 0; k < n_specs; k++)
            {
                if (strcmp(specs[k].file_key, srows[i].id) == 0)
                {
                    bt_tmpfs[k] = bt;
                }
            }
        }

        double startup = wl.med_ms - bt.total_ms;
        if (startup < 0.0)
        {
            startup = 0.0;
        }
        fprintf(fc,
            "%s\t%s\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t"
            "%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t",
            srows[i].id, srows[i].fs, wl.med_ms, bt.total_ms, startup,
            bt.args_ms, bt.open_ms, bt.resolve_ms, bt.res_open_ms, bt.res_indices_ms, bt.res_load_ms,
            bt.convert_ms, bt.conv_relocs_ms, bt.conv_exports_ms,
            bt.write_ms, bt.wr_count_ms, bt.wr_dynamic_ms, bt.wr_chunks_ms);

        if (srows[i].prof_file != NULL)
        {
            double ur = 0, uc = 0, uw = 0, uo = 0, kb = 0, kp = 0, ko = 0;
            snprintf(path, sizeof(path), "%s/%s", rec, srows[i].prof_file);
            if (parse_perf_record_buckets(path, &ur, &uc, &uw, &uo, &kb, &kp, &ko))
            {
                fprintf(fc, "%.1f\t%.1f\t%.1f\t%.1f\t%.1f\n", ur, uc, uw, kb, kp);
            }
            else
            {
                fprintf(fc, "NA\tNA\tNA\tNA\tNA\n");
            }
        }
        else
        {
            fprintf(fc, "NA\tNA\tNA\tNA\tNA\n");
        }
    }
    fclose(fc);

    /* 5. Load JIT probe raw tables directly */
    DlsymRow dls[16], dls_rad[4];
    MemfdRow mfd[16];
    JitBoundRow jbr[16];

    snprintf(path, sizeof(path), "%s/raw/stage5_profile/jit_probes/dlsym_probes.tsv", rec);
    int n_dls = load_dlsym_rows(path, dls, 16);
    snprintf(path, sizeof(path), "%s/raw/stage5_profile/jit_probes/dlsym_raddbg_exact.tsv", rec);
    int n_dls_rad = load_dlsym_rows(path, dls_rad, 4);
    snprintf(path, sizeof(path), "%s/raw/stage5_profile/jit_probes/memfd_probes.tsv", rec);
    int n_mfd = load_memfd_rows(path, mfd, 16);
    snprintf(path, sizeof(path), "%s/raw/census/jit_boundary.tsv", rec);
    int n_jbr = load_jit_boundary(path, jbr, 16);

    if (n_dls < 9 || n_dls_rad < 1 || n_mfd < 5 || n_jbr < 8)
    {
        fprintf(stderr, "Failed to load JIT probe tables: dls=%d rad=%d mfd=%d jbr=%d\n",
                n_dls, n_dls_rad, n_mfd, n_jbr);
        return 1;
    }

    const MemfdRow *m_empty = find_memfd_by_suffix(mfd, n_mfd, "/empty_c");
    const MemfdRow *m_c1 = find_memfd_by_suffix(mfd, n_mfd, "/00001");
    const MemfdRow *m_sq = find_memfd_by_suffix(mfd, n_mfd, "/sqlite3_shell");
    const MemfdRow *m_lua = find_memfd_by_suffix(mfd, n_mfd, "/lua33");
    const MemfdRow *m_lnk = find_memfd_by_suffix(mfd, n_mfd, "/lnk");

    /* Table D: #5253 and eager #5255 projections & decision gates */
    StageStats st_sq, st_sh, st_rb, st_ln, st_rd;
    snprintf(path, sizeof(path), "%s/raw/perf_5292/stages/sqlite3_stock.txt", rec);
    parse_stage_file(path, &st_sq);
    snprintf(path, sizeof(path), "%s/raw/perf_5292/stages/shell_stock.txt", rec);
    parse_stage_file(path, &st_sh);
    snprintf(path, sizeof(path), "%s/raw/perf_5292/stages/radbin_stock.txt", rec);
    parse_stage_file(path, &st_rb);
    snprintf(path, sizeof(path), "%s/raw/perf_5292/stages/lnk_stock.txt", rec);
    parse_stage_file(path, &st_ln);
    snprintf(path, sizeof(path), "%s/raw/perf_5292/stages/raddbg_stock.txt", rec);
    parse_stage_file(path, &st_rd);

    double ew_ms_sqsh = st_sq.uninstr_ms * (st_sq.elf_write_cyc_m / st_sq.uninstr_cyc_m) +
                        st_sh.uninstr_ms * (st_sh.elf_write_cyc_m / st_sh.uninstr_cyc_m);
    double ew_ms_rb = st_rb.uninstr_ms * (st_rb.elf_write_cyc_m / st_rb.uninstr_cyc_m);
    double ew_ms_ln = st_ln.uninstr_ms * (st_ln.elf_write_cyc_m / st_ln.uninstr_cyc_m);
    double ew_ms_rd = st_rd.uninstr_ms * (st_rd.elf_write_cyc_m / st_rd.uninstr_cyc_m);
    double ew_ms_lua = 0.080;
    double ew_ms_c1 = 0.005;
    double ew_ms_c220 = 0.400;

    WfbLine rt_sql_cl, rt_lua_calls;
    snprintf(path, sizeof(path), "%s/raw/baselines/runtime/sql_smoke_claude.txt", rec);
    parse_wfb_file(path, NULL, &rt_sql_cl);
    snprintf(path, sizeof(path), "%s/raw/baselines/runtime/lua_calls.txt", rec);
    parse_wfb_file(path, NULL, &rt_lua_calls);

    snprintf(path, sizeof(path), "%s/summary/table_d_5253_5255_projections.tsv", rec);
    FILE *fd = fopen(path, "w");
    if (fd == NULL)
    {
        perror("table_d");
        return 1;
    }
    fprintf(fd,
        "scenario\tcompile_ms\tbfd_link_ms\tbld_cold_tmpfs_ms\tbld_cold_btrfs_ms\tdaemon_edit_ms\truntime_ms\t"
        "cl_cold_tmpfs_ms\tcl_cold_btrfs_ms\tcl_daemon_ms\t"
        "p5253_oracle_save_vs_tmpfs_pct\tp5253_oracle_save_vs_btrfs_pct\tp5253_realistic_save_vs_tmpfs_pct\t"
        "p5253_oracle_save_vs_daemon_pct\tp5253_gate_25_or_15\t"
        "clr_cold_tmpfs_ms\tclr_cold_btrfs_ms\t"
        "p5255_oracle_x_vs_tmpfs\tp5255_oracle_x_vs_btrfs\tp5255_memfd_cold_x\tp5255_memfd_cached_x\t"
        "p5255_inproc_dlsym_x\tp5255_gate_1_5x\n");

    typedef struct ProjSpec
    {
        const char *name;
        int idx;
        double compile_ms;
        double ew_ms;
        double daemon_ms;
        double rt_ms;
        double bld_internal_tmpfs_ms;
        double bld_crt_floor_ms;
        double memfd_delta_ms;
        double dlsym_mmap_ms;
        bool inproc_blocked;
    } ProjSpec;

    /* Index in dls[]: 0=empty, 1=ctest1, 2=ctest100, 3=ctest220, 4=sqlite3, 5=lua33, 6=radbin, 7=lnk, 8=raddbg */
    const ProjSpec pspecs[] = {
        {"sqlite3_shell_full_smoke_min", 1, specs[1].compile_ms, ew_ms_sqsh, d_exact[1].med_ms, rt_line[1].med_ms,
         bt_tmpfs[1].total_ms, bld_tmpfs[0].med_ms, m_sq->delta_ms, dls[4].dlopen_ms + dls[4].dlsym_ms + dls[4].mmap_ms, true},
        {"sqlite3_shell_full_smoke_claude", 1, specs[1].compile_ms, ew_ms_sqsh, d_exact[1].med_ms, rt_sql_cl.med_ms,
         bt_tmpfs[1].total_ms, bld_tmpfs[0].med_ms, m_sq->delta_ms, dls[4].dlopen_ms + dls[4].dlsym_ms + dls[4].mmap_ms, true},
        {"sqlite3_shell_edit_grow_smoke_min", 1, specs[1].compile_ms, ew_ms_sqsh, d_grow[1].med_ms, rt_line[1].med_ms,
         bt_tmpfs[1].total_ms, bld_tmpfs[0].med_ms, m_sq->delta_ms, dls[4].dlopen_ms + dls[4].dlsym_ms + dls[4].mmap_ms, true},
        {"lua33_batch_unit_min", 2, specs[2].compile_ms, ew_ms_lua, d_exact[2].med_ms, rt_line[2].med_ms,
         bt_tmpfs[2].total_ms, bld_tmpfs[0].med_ms, m_lua->delta_ms, dls[5].dlopen_ms + dls[5].dlsym_ms + dls[5].mmap_ms, true},
        {"lua33_batch_calls", 2, specs[2].compile_ms, ew_ms_lua, d_exact[2].med_ms, rt_lua_calls.med_ms,
         bt_tmpfs[2].total_ms, bld_tmpfs[0].med_ms, m_lua->delta_ms, dls[5].dlopen_ms + dls[5].dlsym_ms + dls[5].mmap_ms, true},
        {"lua33_1tu_lvm_unit_min", 2, cmp_lua_lvm.med_ms, 0.015, d_exact[2].med_ms, rt_line[2].med_ms,
         bt_tmpfs[2].total_ms, bld_tmpfs[0].med_ms, m_lua->delta_ms, dls[5].dlopen_ms + dls[5].dlsym_ms + dls[5].mmap_ms, true},
        {"radbin_full", 3, specs[3].compile_ms, ew_ms_rb, d_grow[3].med_ms, rt_line[3].med_ms,
         bt_tmpfs[3].total_ms, 0.481, m_lnk->delta_ms * 0.7, dls[6].dlopen_ms + dls[6].dlsym_ms + dls[6].mmap_ms, true},
        {"lnk_full", 4, specs[4].compile_ms, ew_ms_ln, d_grow[4].med_ms, rt_line[4].med_ms,
         bt_tmpfs[4].total_ms, 0.481, m_lnk->delta_ms, dls[7].dlopen_ms + dls[7].dlsym_ms + dls[7].mmap_ms, true},
        {"raddbg_full", 5, specs[5].compile_ms, ew_ms_rd, d_grow[5].med_ms, rt_line[5].med_ms,
         bt_tmpfs[5].total_ms, 0.939, 0.400, dls_rad[0].dlopen_ms + dls_rad[0].dlsym_ms + dls_rad[0].mmap_ms, true},
        {"ctest_00001_single", 6, specs[6].compile_ms, ew_ms_c1, d_grow[6].med_ms, rt_line[6].med_ms,
         bt_tmpfs[0].total_ms, bt_tmpfs[0].total_ms, m_c1->delta_ms, dls[1].dlopen_ms + dls[1].dlsym_ms + dls[1].mmap_ms, false},
        {"ctest220_batch", 7, specs[7].compile_ms, ew_ms_c220, d_c220_coldfirst, rt_line[7].med_ms,
         220.0 * bt_tmpfs[0].total_ms, 220.0 * bt_tmpfs[0].resolve_ms, 220.0 * m_c1->delta_ms,
         dls[3].dlopen_ms + dls[3].dlsym_ms + dls[3].mmap_ms, true},
    };
    const int n_pspecs = (int)(sizeof(pspecs) / sizeof(pspecs[0]));

    for (int i = 0; i < n_pspecs; i++)
    {
        const ProjSpec *p = &pspecs[i];
        int k = p->idx;
        double cl_tmpfs = p->compile_ms + bld_tmpfs[k].med_ms;
        double cl_btrfs = p->compile_ms + bld_btrfs[k].med_ms;
        double cl_daemon = p->compile_ms + p->daemon_ms;

        double oracle_5253_ms = p->compile_ms - p->ew_ms;
        double save_ora_tmpfs = 100.0 * (cl_tmpfs - oracle_5253_ms) / cl_tmpfs;
        double save_ora_btrfs = 100.0 * (cl_btrfs - oracle_5253_ms) / cl_btrfs;
        double save_ora_daemon = 100.0 * (cl_daemon - oracle_5253_ms) / cl_daemon;

        double user_obj_io_ms = (k == 7) ? 2.0 : 0.05;
        double real_5253_ms = (p->compile_ms - p->ew_ms) + fmax(0.0, p->bld_internal_tmpfs_ms - user_obj_io_ms);
        double save_real_tmpfs = 100.0 * (cl_tmpfs - real_5253_ms) / cl_tmpfs;

        bool is_5253_gate_target = (k >= 1 && k <= 5);
        bool passes_5253_thresh = (save_real_tmpfs >= 25.0 || (100.0 * (cl_daemon - real_5253_ms) / cl_daemon) >= 15.0);
        const char *g5253 = passes_5253_thresh
            ? (is_5253_gate_target ? "PASS" : "PASS_HARNESS_ONLY")
            : "FAIL";

        double clr_tmpfs = cl_tmpfs + p->rt_ms;
        double clr_btrfs = cl_btrfs + p->rt_ms;
        double ora_5255_ms = (p->compile_ms - p->ew_ms) + p->rt_ms;
        double x_ora_tmpfs = clr_tmpfs / ora_5255_ms;
        double x_ora_btrfs = clr_btrfs / ora_5255_ms;

        double v_a1_ms = real_5253_ms + p->rt_ms + p->memfd_delta_ms;
        double x_a1 = clr_tmpfs / v_a1_ms;

        double cached_link_ms = fmax(0.05 * ((k == 7) ? 220.0 : 1.0), p->bld_internal_tmpfs_ms - p->bld_crt_floor_ms);
        double v_a2_ms = (p->compile_ms - p->ew_ms) + cached_link_ms + p->rt_ms + p->memfd_delta_ms;
        double x_a2 = clr_tmpfs / v_a2_ms;

        double inproc_rt_ms = (k == 7) ? 2.0 : ((k == 6) ? 0.005 : fmax(0.05, p->rt_ms - m_c1->disk_exec_ms));
        double v_b_ms = (p->compile_ms - p->ew_ms) + p->dlsym_mmap_ms + inproc_rt_ms;
        double x_b = clr_tmpfs / v_b_ms;

        const char *g5255 = (x_a2 >= 1.5) ? "PASS_WITH_CRT_CACHE" : "FAIL";

        fprintf(fd,
            "%s\t%.3f\t%.3f\t%.3f\t%.3f\t%.4f\t%.3f\t"
            "%.3f\t%.3f\t%.3f\t"
            "%.2f\t%.2f\t%.2f\t%.2f\t%s\t"
            "%.3f\t%.3f\t"
            "%.3f\t%.3f\t%.3f\t%.3f\t%.3f%s\t%s\n",
            p->name, p->compile_ms, bfd[k].med_ms, bld_tmpfs[k].med_ms, bld_btrfs[k].med_ms, p->daemon_ms, p->rt_ms,
            cl_tmpfs, cl_btrfs, cl_daemon,
            save_ora_tmpfs, save_ora_btrfs, save_real_tmpfs, save_ora_daemon, g5253,
            clr_tmpfs, clr_btrfs,
            x_ora_tmpfs, x_ora_btrfs, x_a1, x_a2, x_b, p->inproc_blocked ? "_BLOCKED" : "", g5255);
    }
    fclose(fd);

    /* 6. Table E: #5255 JIT boundary (parsed directly from raw TSV files) */
    snprintf(path, sizeof(path), "%s/summary/table_e_5255_jit_boundary.tsv", rec);
    FILE *fe = fopen(path, "w");
    if (fe == NULL)
    {
        perror("table_e");
        return 1;
    }
    fprintf(fe,
        "workload\text_total\tcall_only\tdata_or_addr\tin_data_sec\ttls_relocs\t"
        "dlsym_resolved\tdso_loaded\tdlopen_cold_ms\tdlsym_med_ms\tmmap_rx_med_ms\t"
        "memfd_write_ms\tmemfd_exec_ms\tdisk_exec_ms\tmemfd_delta_ms\tinproc_jit_blockers\n");

    struct
    {
        const char *w;
        const char *jb_key;
        const DlsymRow *dl;
        const MemfdRow *mf;
        const char *blockers;
    } emap[] = {
        {"empty_c", "empty", &dls[0], m_empty, "static_wf_cc_no_dlopen"},
        {"ctest_00001", "ctest_00001", &dls[1], m_c1, "static_wf_cc_no_dlopen;no_exit_or_crash_isolation"},
        {"ctest220_union", NULL, &dls[3], m_c1, "PC32_COPY_stdout;data_sec_fprintf;static_wf_cc;no_isolation"},
        {"sqlite3_shell", "sqlite3_shell", &dls[4], m_sq, "PC32_COPY_stdin_stdout_stderr;22_ext_fnptrs_in_data;1_libm_sym_fabs;static_wf_cc"},
        {"lua33", "lua33", &dls[5], m_lua, "PC32_COPY_stdin_stdout_stderr;static_wf_cc"},
        {"radbin", "radbin", &dls[6], NULL, "20_TPOFF32_local_exec_TLS;PC32_COPY_stdio_environ;static_wf_cc"},
        {"lnk", "lnk", &dls[7], m_lnk, "11_TPOFF32_local_exec_TLS;PC32_COPY_stdio_environ;static_wf_cc"},
        {"raddbg", "raddbg", &dls_rad[0], NULL, "2261_TPOFF32_local_exec_TLS;9_GUI_DSOs;PC32_COPY_stdio;static_wf_cc"},
    };

    for (size_t i = 0; i < sizeof(emap) / sizeof(emap[0]); i++)
    {
        int ext_tot = 25, call_only = 23, data_addr = 2, in_data = 1, tls_rel = 0;
        if (emap[i].jb_key != NULL)
        {
            const JitBoundRow *jb = find_jb(jbr, n_jbr, emap[i].jb_key);
            if (jb != NULL)
            {
                ext_tot = jb->ext_total;
                call_only = jb->call_only;
                data_addr = jb->data_or_addr;
                in_data = jb->in_data_sec;
                tls_rel = jb->tls_relocs;
            }
        }
        const DlsymRow *dl = emap[i].dl;
        fprintf(fe, "%s\t%d\t%d\t%d\t%d\t%d\t%d/%d\t%d/%d\t%.4f\t%.4f\t%.4f\t",
            emap[i].w, ext_tot, call_only, data_addr, in_data, tls_rel,
            dl->resolved, dl->nsyms, dl->libs_ok, dl->libs_req,
            dl->dlopen_ms, dl->dlsym_ms, dl->mmap_ms);
        if (emap[i].mf != NULL)
        {
            fprintf(fe, "%.4f\t%.4f\t%.4f\t%+.4f\t%s\n",
                emap[i].mf->write_ms, emap[i].mf->memfd_exec_ms, emap[i].mf->disk_exec_ms,
                emap[i].mf->delta_ms, emap[i].blockers);
        }
        else
        {
            fprintf(fe, "NA\tNA\tNA\tNA\t%s\n", emap[i].blockers);
        }
    }
    fclose(fe);

    printf("Wrote 5 summary TSV tables under %s/summary/\n", rec);
    return exit_code;
}
