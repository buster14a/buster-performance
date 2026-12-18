#define _GNU_SOURCE
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct TuCost
{
    char* path;
    double compile_us;
    double write_us;
    uint64_t elf_bytes;
} TuCost;

static int cmp_dbl_desc(const void* a, const void* b)
{
    double da = *(const double*)a;
    double db = *(const double*)b;
    return (da > db) ? -1 : (da < db ? 1 : 0);
}

static int cmp_dbl_asc(const void* a, const void* b)
{
    double da = *(const double*)a;
    double db = *(const double*)b;
    return (da < db) ? -1 : (da > db ? 1 : 0);
}

static double pct_dbl(const double* sorted, size_t n, double p)
{
    double r = 0.0;
    if (n > 0u)
    {
        double pos = (p / 100.0) * (double)(n - 1u);
        size_t lo = (size_t)pos;
        size_t hi = (lo + 1u < n) ? (lo + 1u) : lo;
        double frac = pos - (double)lo;
        r = sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
    }
    return r;
}

static TuCost* load_tu_costs(const char* path, size_t* out_n)
{
    FILE* f = fopen(path, "r");
    TuCost* arr = NULL;
    size_t n = 0u;
    size_t cap = 0u;
    if (f != NULL)
    {
        char line[4096];
        bool first = true;
        while (fgets(line, sizeof(line), f) != NULL)
        {
            if (first) { first = false; continue; }
            char* t1 = strchr(line, '\t');
            if (t1 == NULL) continue;
            char* p = t1 + 1;
            char* t2 = strchr(p, '\t');
            if (t2 == NULL) continue;
            *t2 = '\0';
            double comp = 0.0;
            double wr = 0.0;
            unsigned long long eb = 0u;
            if (sscanf(t2 + 1, "%lf\t%lf\t%llu", &comp, &wr, &eb) != 3) continue;
            if (n == cap)
            {
                cap = cap ? cap * 2u : 64u;
                arr = realloc(arr, cap * sizeof(TuCost));
            }
            arr[n].path = strdup(p);
            arr[n].compile_us = comp;
            arr[n].write_us = wr;
            arr[n].elf_bytes = (uint64_t)eb;
            n += 1u;
        }
        fclose(f);
    }
    *out_n = n;
    return arr;
}

static double find_tu_us(const TuCost* costs, size_t n, const char* path)
{
    for (size_t i = 0u; i < n; i += 1u)
    {
        if (strcmp(costs[i].path, path) == 0) return costs[i].compile_us;
    }
    /* Match by basename fallback (for relative RAD paths) */
    const char* b1 = strrchr(path, '/');
    b1 = (b1 != NULL) ? b1 + 1 : path;
    for (size_t i = 0u; i < n; i += 1u)
    {
        const char* b2 = strrchr(costs[i].path, '/');
        b2 = (b2 != NULL) ? b2 + 1 : costs[i].path;
        if (strcmp(b1, b2) == 0) return costs[i].compile_us;
    }
    return -1.0;
}

/* Simulate exact N-core dynamic queue execution (longest-first or given order) */
static void sim_multicore(const double* tu_us, size_t n, int cores, bool lpt_sort,
                          double* out_wall_ms, double* out_cpu_ms, double* out_max_tu_ms)
{
    double* work = malloc((n + 1u) * sizeof(double));
    double sum_us = 0.0;
    double max_us = 0.0;
    for (size_t i = 0u; i < n; i += 1u)
    {
        work[i] = tu_us[i];
        sum_us += tu_us[i];
        if (tu_us[i] > max_us) max_us = tu_us[i];
    }
    if (lpt_sort) qsort(work, n, sizeof(double), cmp_dbl_desc);

    double lane[16];
    memset(lane, 0, sizeof(lane));
    for (size_t i = 0u; i < n; i += 1u)
    {
        int best = 0;
        for (int c = 1; c < cores; c += 1)
        {
            if (lane[c] < lane[best]) best = c;
        }
        lane[best] += work[i];
    }
    double wall_us = 0.0;
    for (int c = 0; c < cores; c += 1)
    {
        if (lane[c] > wall_us) wall_us = lane[c];
    }
    *out_wall_ms = wall_us / 1000.0;
    *out_cpu_ms = sum_us / 1000.0;
    *out_max_tu_ms = max_us / 1000.0;
    free(work);
}

/* Simulate debounce + TU-boundary abort on a save burst of K files arriving over burst_dur_ms,
 * where each file triggers a set of TUs (e.g., 1 TU for .c or fanout TUs for .h).
 * Also simulates realistic double-save / formatter bursts with TU-boundary cancellation.
 */
static void sim_burst_debounce(const char* label, const double* tu_us, size_t tu_n,
                               int cores, int n_saves, double burst_dur_ms, double debounce_ms)
{
    /* Save arrival times: evenly spaced across [0, burst_dur_ms] */
    double* t_arr = malloc((size_t)n_saves * sizeof(double));
    for (int i = 0; i < n_saves; i += 1)
    {
        t_arr[i] = (n_saves > 1) ? (burst_dur_ms * (double)i / (double)(n_saves - 1)) : 0.0;
    }

    /* Walk saves with debounce window W:
     * A speculative job starts at t_start = t_arr[k] + W if no newer save arrives before t_start.
     * Wait: with W == 0, every save starts immediately (or aborts previous in-flight job!).
     * With W > 0, each new save resets the debounce timer to t_now + W (trailing-edge debounce).
     */
    int jobs_started = 0;
    int jobs_aborted = 0;
    int jobs_completed_stale = 0;
    int jobs_completed_final = 0;
    double wasted_cpu_ms = 0.0;
    double useful_cpu_ms = 0.0;
    double total_wall_to_ready_ms = 0.0;

    /* Compute single job full duration & per-core schedule */
    double job_wall_ms = 0.0;
    double job_cpu_ms = 0.0;
    double max_tu_ms = 0.0;
    sim_multicore(tu_us, tu_n, cores, false, &job_wall_ms, &job_cpu_ms, &max_tu_ms);

    int i = 0;
    while (i < n_saves)
    {
        /* Trailing-edge debounce: coalesce consecutive saves separated by <= debounce_ms */
        int j = i;
        while (j + 1 < n_saves && (t_arr[j + 1] - t_arr[j]) < debounce_ms)
        {
            j += 1;
        }
        double t_launch = t_arr[j] + debounce_ms;
        bool has_next = (j + 1 < n_saves);
        double t_next = has_next ? t_arr[j + 1] : 1e18;

        jobs_started += 1;
        if (!has_next)
        {
            jobs_completed_final += 1;
            useful_cpu_ms += job_cpu_ms;
            total_wall_to_ready_ms = (t_launch + job_wall_ms) - t_arr[n_saves - 1];
        }
        else if (t_next < t_launch + job_wall_ms)
        {
            /* Next save arrives mid-flight -> abort at TU boundaries! */
            jobs_aborted += 1;
            double elapsed_ms = t_next - t_launch;
            /* Simulate exact CPU spent on cores up to TU boundary >= elapsed_ms */
            double lane[16];
            memset(lane, 0, sizeof(lane));
            double spent_us = 0.0;
            for (size_t u = 0u; u < tu_n; u += 1u)
            {
                int best = 0;
                for (int c = 1; c < cores; c += 1)
                {
                    if (lane[c] < lane[best]) best = c;
                }
                if (lane[best] < elapsed_ms * 1000.0)
                {
                    lane[best] += tu_us[u];
                    spent_us += tu_us[u];
                }
                else
                {
                    break;
                }
            }
            wasted_cpu_ms += spent_us / 1000.0;
        }
        else
        {
            /* Finished before next save arrived, then immediately invalidated by next save! */
            jobs_completed_stale += 1;
            wasted_cpu_ms += job_cpu_ms;
        }
        i = j + 1;
    }

    double tot_cpu = useful_cpu_ms + wasted_cpu_ms;
    double waste_pct = tot_cpu > 0.0 ? (100.0 * wasted_cpu_ms / tot_cpu) : 0.0;
    double abort_rate = jobs_started > 0 ? (100.0 * (double)jobs_aborted / (double)jobs_started) : 0.0;

    printf("DEBOUNCE_SIM\t%s\tcores=%d\tsaves=%d\tburst_ms=%.2f\tdebounce_ms=%.0f\t"
           "jobs_started=%d\taborted=%d\tabort_pct=%.1f\tstale_done=%d\tfinal_done=%d\t"
           "useful_cpu_ms=%.3f\twasted_cpu_ms=%.3f\twaste_pct=%.1f\tready_after_last_save_ms=%.3f\n",
           label, cores, n_saves, burst_dur_ms, debounce_ms,
           jobs_started, jobs_aborted, abort_rate, jobs_completed_stale, jobs_completed_final,
           useful_cpu_ms, wasted_cpu_ms, waste_pct, total_wall_to_ready_ms);
    free(t_arr);
}

static int cmd_header_costs(const char* label, const char* per_tu_tsv, const char* top_rdeps_tsv)
{
    size_t n_costs = 0u;
    TuCost* costs = load_tu_costs(per_tu_tsv, &n_costs);
    if (n_costs == 0u)
    {
        fprintf(stderr, "header-costs: no TU costs in %s\n", per_tu_tsv);
        return 1;
    }
    FILE* f = fopen(top_rdeps_tsv, "r");
    if (f == NULL)
    {
        fprintf(stderr, "header-costs: cannot open %s\n", top_rdeps_tsv);
        return 1;
    }
    char* line = malloc(2u << 20);
    bool first = true;
    while (fgets(line, 2u << 20, f) != NULL)
    {
        if (first) { first = false; continue; }
        size_t len = strlen(line);
        while (len > 0u && (line[len - 1u] == '\n' || line[len - 1u] == '\r')) line[--len] = '\0';
        char* t1 = strchr(line, '\t');
        if (t1 == NULL) continue;
        *t1 = '\0';
        char* t2 = strchr(t1 + 1, '\t');
        if (t2 == NULL) continue;
        *t2 = '\0';
        int cnt = atoi(t1 + 1);
        double* tus = calloc((size_t)(cnt + 4), sizeof(double));
        size_t matched = 0u;
        char* p = t2 + 1;
        while (*p != '\0')
        {
            char* comma = strchr(p, ',');
            if (comma != NULL) *comma = '\0';
            double u = find_tu_us(costs, n_costs, p);
            if (u >= 0.0) tus[matched++] = u;
            if (comma == NULL) break;
            p = comma + 1;
        }
        double w1 = 0.0, c1 = 0.0, m1 = 0.0;
        double w8 = 0.0, c8 = 0.0, m8 = 0.0;
        sim_multicore(tus, matched, 1, false, &w1, &c1, &m1);
        sim_multicore(tus, matched, 8, false, &w8, &c8, &m8);
        printf("HDR_COST\t%s\theader=%s\ttus=%zu\t1c_wall_ms=%.3f\t8c_wall_ms=%.3f\tcpu_sum_ms=%.3f\tmax_tu_ms=%.3f\n",
               label, line, matched, w1, w8, c1, m1);
        free(tus);
    }
    free(line);
    fclose(f);

    /* Also print TU compile-time percentiles */
    double* sorted = malloc(n_costs * sizeof(double));
    for (size_t i = 0u; i < n_costs; i += 1u) sorted[i] = costs[i].compile_us;
    qsort(sorted, n_costs, sizeof(double), cmp_dbl_asc);
    printf("TU_DIST\t%s\tn=%zu\tp50_us=%.1f\tp95_us=%.1f\tmax_us=%.1f\n",
           label, n_costs, pct_dbl(sorted, n_costs, 50.0), pct_dbl(sorted, n_costs, 95.0), sorted[n_costs - 1u]);
    free(sorted);
    for (size_t i = 0u; i < n_costs; i += 1u) free(costs[i].path);
    free(costs);
    return 0;
}

static int cmd_debounce_suite(const char* label, const char* per_tu_tsv, int cores,
                              int n_saves, double burst_dur_ms)
{
    size_t n_costs = 0u;
    TuCost* costs = load_tu_costs(per_tu_tsv, &n_costs);
    if (n_costs == 0u) return 1;
    double* tus = malloc(n_costs * sizeof(double));
    for (size_t i = 0u; i < n_costs; i += 1u) tus[i] = costs[i].compile_us;
    const double windows[3] = { 0.0, 25.0, 100.0 };
    for (int w = 0; w < 3; w += 1)
    {
        sim_burst_debounce(label, tus, n_costs, cores, n_saves, burst_dur_ms, windows[w]);
    }
    free(tus);
    for (size_t i = 0u; i < n_costs; i += 1u) free(costs[i].path);
    free(costs);
    return 0;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc < 2)
    {
        fprintf(stderr, "usage: part_c_debounce <header-costs|debounce-suite> ...\n");
    }
    else if (strcmp(argv[1], "header-costs") == 0 && argc >= 5)
    {
        rc = cmd_header_costs(argv[2], argv[3], argv[4]);
    }
    else if (strcmp(argv[1], "debounce-suite") == 0 && argc >= 7)
    {
        rc = cmd_debounce_suite(argv[2], argv[3], atoi(argv[4]), atoi(argv[5]), strtod(argv[6], NULL));
    }
    return rc;
}
