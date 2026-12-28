// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check every placement, then report medians and the paired uncertainty at those placements.
// Run from the record directory with "paired runtime", "paired cache", "paired layout", "paired fill", "paired seeds" or "paired nudge".
#define main unused_wob_main
#include <buster/tools/dev/opt_bench.c>
#undef main

enum
{
    tasks = 8,
    suite = 6,
    versions = 4,
    placements = 3,
    metrics = 5,
    samples = 28
};

static const char* const names[] = { "mix1", "arithmetic", "calls", "closures", "strings", "tables", "main", "rad" };
static const char* const builds[] = { "base", "fast", "zero", "wide" };
static const char* const shifted[] = { "base", "fast", "bpad", "fpad" };
static const char* const counters[][metrics] = {
    { "ns", "cycles", "insns", "branches", "misses" },
    { "ns", "ic_total", "ic_miss", "op_total", "op_miss" },
};
static double raw[tasks][metrics][placements][versions][samples];

static void require(bool ok, const char* path)
{
    if (!ok)
    {
        fprintf(stderr, "cannot validate %s\n", path);
        exit(1);
    }
}

static FILE* open_path(const char* directory, const char* file, const char* mode)
{
    char path[512];
    int n = snprintf(path, sizeof(path), "%s/%s", directory, file);
    require(n > 0 && (size_t)n < sizeof(path), directory);
    FILE* const stream = fopen(path, mode);
    require(stream != NULL, path);
    return stream;
}

static void read_placement(const char* directory, const char* file, unsigned k, bool cache, bool layout, unsigned pairs,
                           const char* left, const char* right)
{
    const bool nudge = strcmp(directory, "nudge") == 0;
    const unsigned stop = nudge ? 1u : layout ? suite : tasks;
    const char* const header = nudge ? "\tindirect_misses\t" : cache ? "\tic_miss\t" : "\tcycles\t";
    FILE* const f = open_path(directory, file, "r");
    char line[1024];
    require(fgets(line, sizeof(line), f) != NULL && strstr(line, header) != NULL, file);
    for (unsigned r = 0u; r < pairs; r += 1u)
    {
        for (unsigned i = layout ? 1u : 0u; i < stop; i += 1u)
        {
            for (unsigned j = 0u; j < (cache ? versions : 2u); j += 1u)
            {
                static const unsigned offset[] = { 0u, 1u, 3u, 2u };
                const unsigned arm = cache ? (r + i + offset[j]) % versions : j ^ ((r + i - (unsigned)layout) & 1u);
                const char* const expected = nudge ? shifted[arm] : cache ? builds[arm] : arm == 0u ? left : right;
                unsigned placement, pair, step, index;
                char task[32], label[32];
                unsigned long v[17];
                int used = 0;
                require(fgets(line, sizeof(line), f) != NULL, file);
                int cols = sscanf(line, "%31s %u %u %u %u %31s %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu%n",
                                  task, &placement, &pair, &step, &index, label, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6],
                                  &v[7], &v[8], &v[9], &v[10], &v[11], &v[12], &v[13], &v[14], &v[15], &v[16], &used);
                require(cols == 23 && strcmp(line + used, "\n") == 0 && placement == k && pair == r && step == j && index == arm &&
                        strcmp(task, nudge ? "tables" : names[i]) == 0 && strcmp(label, expected) == 0 && v[0] > 0u, file);
                raw[i][0][k][arm][r] = (double)v[0];
                for (unsigned h = 0u; h < 4u; h += 1u)
                {
                    unsigned long* const p = v + 5u + h * 3u;
                    require(p[0] > 0u && p[1] > 0u && p[1] == p[2], file);
                    raw[i][h + 1u][k][arm][r] = (double)p[0];
                }
            }
        }
    }
    require(fgetc(f) == EOF && !ferror(f) && fclose(f) == 0, file);
}

// Resample whole rounds jointly for all six workloads within each placement.
// Fixed executable placements, fresh indices between them. No pooling across workloads.
static void summarize_suite(FILE* f, const char* name, unsigned metric, double geomean, unsigned n, unsigned b)
{
    uint64_t rng = UINT64_C(0x2026122757630001);
    double boot[BUSTER_WOB_BOOT_RESAMPLES];
    for (unsigned r = 0u; r < BUSTER_WOB_BOOT_RESAMPLES; r += 1u)
    {
        double g[suite];
        double q[suite][placements];
        for (unsigned k = 0u; k < placements; k += 1u)
        {
            unsigned indices[samples];
            for (unsigned j = 0u; j < n; j += 1u)
            {
                indices[j] = (unsigned)(wob_splitmix64(&rng) % n);
            }
            for (unsigned i = 0u; i < suite; i += 1u)
            {
                double x[samples], y[samples];
                for (unsigned j = 0u; j < n; j += 1u)
                {
                    x[j] = raw[i][metric][k][0][indices[j]];
                    y[j] = raw[i][metric][k][b][indices[j]];
                }
                q[i][k] = wob_median(y, n) / wob_median(x, n);
            }
        }
        for (unsigned i = 0u; i < suite; i += 1u)
        {
            g[i] = wob_median(q[i], placements);
        }
        boot[r] = wob_geomean(g, suite);
    }
    qsort(boot, BUSTER_WOB_BOOT_RESAMPLES, sizeof(double), wob_cmp_double);
    const double lo = wob_quantile_sorted(boot, BUSTER_WOB_BOOT_RESAMPLES, 0.025);
    const double hi = wob_quantile_sorted(boot, BUSTER_WOB_BOOT_RESAMPLES, 0.975);
    fprintf(f, "%s\t%s\t%.7f\t%.7f\t%.7f\n", name, counters[0][metric], geomean, lo, hi);
}

static void summarize_placements(const char* directory)
{
    const bool cache = strcmp(directory, "cache") == 0;
    const bool layout = strcmp(directory, "layout") == 0;
    const bool fill = strcmp(directory, "fill") == 0;
    const unsigned n = cache ? samples : 25u;
    const unsigned count = layout || fill ? 2u : versions;
    FILE* const detail = open_path(directory, "by-order.tsv", "w");
    FILE* const summary = open_path(directory, "summary.tsv", "w");
    FILE* const geo = cache || layout ? NULL : open_path(directory, "geomean.tsv", "w");
    fprintf(detail, "build\ttask\tmetric\torder\tpairs\tbase_median\tcandidate_median\tratio\tlo95\thi95\tp\tbase_iqr\tcandidate_iqr\tmedian_pair_ratio\n");
    fprintf(summary, "build\ttask\tmetric\tp0\tp1\tp2\tmedian\tmedian_pair_ratio\tguard\n");
    if (geo != NULL)
    {
        fprintf(geo, "build\tmetric\tgeomean\tlo95\thi95\n");
    }
    for (unsigned v = cache || layout || fill ? 1u : 0u; v < count; v += 1u)
    {
        const unsigned b = cache ? v : 1u;
        const char* const name = layout ? "hold" : fill ? "fill" : builds[v];
        for (unsigned k = 0u; k < placements && (!cache || v == 1u); k += 1u)
        {
            char file[128];
            snprintf(file, sizeof(file), "%s.%u.tsv", cache ? "all" : name, k);
            read_placement(directory, file, k, cache, layout, n, layout ? "fast" : "base", name);
        }
        for (unsigned m = 0u; m < metrics; m += 1u)
        {
            double g[tasks];
            for (unsigned i = layout ? 1u : 0u; i < (layout ? suite : tasks); i += 1u)
            {
                double q[placements], paired[placements];
                for (unsigned k = 0u; k < placements; k += 1u)
                {
                    double* const x = raw[i][m][k][0];
                    double* const y = raw[i][m][k][b];
                    double ratios[samples];
                    for (unsigned j = 0u; j < n; j += 1u)
                    {
                        ratios[j] = y[j] / x[j];
                    }
                    paired[k] = wob_median(ratios, n);
                    WobStats s;
                    require(wob_compute_stats(x, y, n, &s), "stats");
                    q[k] = s.ratio_med;
                    fprintf(detail, "%s\t%s\t%s\t%u\t%u\t%.1f\t%.1f\t%.7f\t%.7f\t%.7f\t%.7g\t%.1f\t%.1f\t%.7f\n",
                            name, names[i], counters[cache][m], k, n, s.med_a, s.med_b, q[k], s.ci_lo, s.ci_hi,
                            s.wilcoxon_p, s.iqr_a, s.iqr_b, paired[k]);
                }
                g[i] = wob_median(q, placements);
                const double limit = i >= 1u && i < suite ? 1.02 : 1.01;
                const char* verdict = cache || layout || fill || m >= 2u ? "-" : g[i] <= limit ? "pass" : "fail";
                fprintf(summary, "%s\t%s\t%s\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%s\n",
                        name, names[i], counters[cache][m], q[0], q[1], q[2], g[i], wob_median(paired, placements), verdict);
            }
            if (geo != NULL && m < 2u)
            {
                summarize_suite(geo, name, m, wob_geomean(g, suite), n, b);
            }
        }
    }
    require(fclose(detail) == 0 && fclose(summary) == 0 && (geo == NULL || fclose(geo) == 0), "writing tables");
}

// Separate sensitivity test. The replicate here is an entire matched pair of layouts,
// including all eight workloads. Do not mix the 12 seeds into the three-placement guard.
static void summarize_seeds(void)
{
    enum { seeds = 12, repeats = 6 };
    FILE* const points = open_path("seeds", "by-seed.tsv", "w");
    FILE* const summary = open_path("seeds", "summary.tsv", "w");
    fprintf(points, "seed\ttask\tmetric\tbase\tfast\tratio\n");
    fprintf(summary, "task\tmetric\tgeomean\tlo95\thi95\tmedian\tmin\tmax\tbelow_one\n");
    double ratios[metrics][tasks + 1u][seeds];
    for (unsigned s = 0u; s < seeds; s += 1u)
    {
        char file[32], left[16], right[16];
        snprintf(file, sizeof(file), "%03u.tsv", s + 1u);
        snprintf(left, sizeof(left), "b%03u", s + 1u);
        snprintf(right, sizeof(right), "f%03u", s + 1u);
        read_placement("seeds", file, 0u, false, false, repeats, left, right);
        for (unsigned m = 0u; m < metrics; m += 1u)
        {
            double q[tasks];
            for (unsigned i = 0u; i < tasks; i += 1u)
            {
                const double a = wob_median(raw[i][m][0][0], repeats);
                const double b = wob_median(raw[i][m][0][1], repeats);
                q[i] = b / a;
                ratios[m][i][s] = q[i];
                fprintf(points, "%u\t%s\t%s\t%.1f\t%.1f\t%.7f\n", s + 1u, names[i], counters[0][m], a, b, q[i]);
            }
            ratios[m][tasks][s] = wob_geomean(q, suite);
        }
    }
    for (unsigned m = 0u; m < metrics; m += 1u)
    {
        for (unsigned i = 0u; i <= tasks; i += 1u)
        {
            uint64_t rng = UINT64_C(0x2026122757630012);
            double boot[BUSTER_WOB_BOOT_RESAMPLES];
            double* const q = ratios[m][i];
            for (unsigned r = 0u; r < BUSTER_WOB_BOOT_RESAMPLES; r += 1u)
            {
                double y[seeds];
                for (unsigned s = 0u; s < seeds; s += 1u)
                {
                    y[s] = q[wob_splitmix64(&rng) % seeds];
                }
                boot[r] = wob_geomean(y, seeds);
            }
            qsort(boot, BUSTER_WOB_BOOT_RESAMPLES, sizeof(double), wob_cmp_double);
            const double lo = wob_quantile_sorted(boot, BUSTER_WOB_BOOT_RESAMPLES, 0.025);
            const double hi = wob_quantile_sorted(boot, BUSTER_WOB_BOOT_RESAMPLES, 0.975);
            qsort(q, seeds, sizeof(double), wob_cmp_double);
            unsigned below = 0u;
            for (unsigned s = 0u; s < seeds; s += 1u)
            {
                below += q[s] < 1.0;
            }
            fprintf(summary, "%s\t%s\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%u\n",
                    i == tasks ? "suite" : names[i], counters[0][m], wob_geomean(q, seeds), lo, hi,
                    wob_median(q, seeds), q[0], q[seeds - 1u], below);
        }
    }
    require(fclose(points) == 0 && fclose(summary) == 0, "writing seed results");
}

// Diagnostic for 'tables'. Each of the four builds runs once per round.
// The first two arms use the linked address of luaV_execute and the two
// remaining arms put only that function 16 bytes earlier.
static void summarize_nudge(void)
{
    static const char* const metric[] = { "ns", "cycles", "instructions", "branch_misses", "indirect_misses" };
    static const unsigned compare[][2] = { { 0u, 1u }, { 0u, 2u }, { 1u, 3u }, { 2u, 3u } };
    FILE* const output = open_path("nudge", "summary.tsv", "w");
    fprintf(output, "seed\tref\ttrial\tmetric\tref_med\ttrial_med\tratio\tlo95\thi95\tfewer\n");
    for (unsigned seed = 2u; seed <= 5u; seed += 1u)
    {
        char file[16];
        snprintf(file, sizeof(file), "%u.tsv", seed);
        read_placement("nudge", file, 0u, true, false, samples, NULL, NULL);
        for (unsigned p = 0u; p < sizeof(compare) / sizeof(compare[0]); p += 1u)
        {
            const unsigned a = compare[p][0], b = compare[p][1];
            for (unsigned m = 0u; m < metrics; m += 1u)
            {
                double* x = raw[0][m][0][a];
                double* y = raw[0][m][0][b];
                unsigned fewer = 0u;
                for (unsigned r = 0u; r < samples; r += 1u)
                {
                    fewer += y[r] < x[r];
                }
                WobStats s;
                require(wob_compute_stats(x, y, samples, &s), file);
                fprintf(output, "%u\t%s\t%s\t%s\t%.1f\t%.1f\t%.7f\t%.7f\t%.7f\t%u\n", seed, shifted[a], shifted[b], metric[m],
                        s.med_a, s.med_b, s.ratio_med, s.ci_lo, s.ci_hi, fewer);
            }
        }
    }
    require(fclose(output) == 0, "writing nudge results");
}

int main(int argc, char** argv)
{
    require(argc == 2, "paired runtime|cache|layout|fill|seeds|nudge");
    if (strcmp(argv[1], "nudge") == 0)
    {
        summarize_nudge();
    }
    else if (strcmp(argv[1], "seeds") == 0)
    {
        summarize_seeds();
    }
    else
    {
        require(strcmp(argv[1], "runtime") == 0 || strcmp(argv[1], "cache") == 0 ||
                strcmp(argv[1], "layout") == 0 || strcmp(argv[1], "fill") == 0, "mode");
        summarize_placements(argv[1]);
    }
    return 0;
}
