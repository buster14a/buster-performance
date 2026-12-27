// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check every placement, then report medians and the paired uncertainty at those placements.
// Run from the record directory with "paired runtime" or "paired cache".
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

static void read_placement(const char* directory, unsigned k, unsigned version, bool cache, unsigned pairs)
{
    char file[128];
    snprintf(file, sizeof(file), "%s.%u.tsv", cache ? "all" : builds[version], k);
    FILE* const f = open_path(directory, file, "r");
    char line[1024];
    require(fgets(line, sizeof(line), f) != NULL && strstr(line, cache ? "\tic_miss\t" : "\tcycles\t") != NULL, file);
    for (unsigned r = 0u; r < pairs; r += 1u)
    {
        for (unsigned i = 0u; i < tasks; i += 1u)
        {
            for (unsigned j = 0u; j < (cache ? versions : 2u); j += 1u)
            {
                static const unsigned offset[] = { 0u, 1u, 3u, 2u };
                const unsigned arm = cache ? (r + i + offset[j]) % versions : j ^ ((r + i) & 1u);
                const unsigned build = cache ? arm : arm == 0u ? 0u : version;
                unsigned placement, pair, step, index;
                char task[32], label[32];
                unsigned long v[17];
                int used = 0;
                require(fgets(line, sizeof(line), f) != NULL, file);
                int cols = sscanf(line, "%31s %u %u %u %u %31s %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu%n",
                                  task, &placement, &pair, &step, &index, label, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6],
                                  &v[7], &v[8], &v[9], &v[10], &v[11], &v[12], &v[13], &v[14], &v[15], &v[16], &used);
                require(cols == 23 && strcmp(line + used, "\n") == 0 && placement == k && pair == r && step == j && index == arm &&
                        strcmp(task, names[i]) == 0 && strcmp(label, builds[build]) == 0 && v[0] > 0u, file);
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
static void summarize_suite(FILE* f, unsigned version, unsigned metric, double geomean, unsigned n, unsigned b)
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
    fprintf(f, "%s\t%s\t%.7f\t%.7f\t%.7f\n", builds[version], counters[0][metric], geomean, lo, hi);
}

int main(int argc, char** argv)
{
    require(argc >= 2 && (strcmp(argv[1], "runtime") == 0 || strcmp(argv[1], "cache") == 0), "paired runtime|cache [versions]");
    const char* const directory = argv[1];
    const bool cache = strcmp(directory, "cache") == 0;
    const unsigned n = cache ? samples : 25u;
    const unsigned count = argc > 2 ? (unsigned)atoi(argv[2]) : versions;
    require(count >= 1u && count <= versions, "version count");
    FILE* const detail = open_path(directory, "by-order.tsv", "w");
    FILE* const summary = open_path(directory, "summary.tsv", "w");
    FILE* const geo = cache ? NULL : open_path(directory, "geomean.tsv", "w");
    fprintf(detail, "build\ttask\tmetric\torder\tpairs\tbase_median\tcandidate_median\tratio\tlo95\thi95\tp\tbase_iqr\tcandidate_iqr\tmedian_pair_ratio\n");
    fprintf(summary, "build\ttask\tmetric\tp0\tp1\tp2\tmedian\tmedian_pair_ratio\tguard\n");
    if (geo != NULL)
    {
        fprintf(geo, "build\tmetric\tgeomean\tlo95\thi95\n");
    }
    for (unsigned v = cache ? 1u : 0u; v < count; v += 1u)
    {
        const unsigned b = cache ? v : 1u;
        for (unsigned k = 0u; k < placements && (!cache || v == 1u); k += 1u)
        {
            read_placement(directory, k, v, cache, n);
        }
        for (unsigned m = 0u; m < metrics; m += 1u)
        {
            double g[tasks];
            for (unsigned i = 0u; i < tasks; i += 1u)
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
                            builds[v], names[i], counters[cache][m], k, n, s.med_a, s.med_b, q[k], s.ci_lo, s.ci_hi,
                            s.wilcoxon_p, s.iqr_a, s.iqr_b, paired[k]);
                }
                g[i] = wob_median(q, placements);
                const double limit = i >= 1u && i < suite ? 1.02 : 1.01;
                const char* verdict = cache || m >= 2u ? "-" : g[i] <= limit ? "pass" : "fail";
                fprintf(summary, "%s\t%s\t%s\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%s\n",
                        builds[v], names[i], counters[cache][m], q[0], q[1], q[2], g[i], wob_median(paired, placements), verdict);
            }
            if (!cache && m < 2u)
            {
                summarize_suite(geo, v, m, wob_geomean(g, suite), n, b);
            }
        }
    }
    require(fclose(detail) == 0 && fclose(summary) == 0 && (geo == NULL || fclose(geo) == 0), "writing tables");
    return 0;
}
