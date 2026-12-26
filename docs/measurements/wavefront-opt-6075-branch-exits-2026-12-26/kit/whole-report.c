// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// whole-report PREFIX ARM... < runs.tsv. Columns in the input are from whole and watch.c.
#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_ARMS = 12,
    LAYOUTS = 8,
    ROUNDS = 4,
    METRICS = 5,
    PROGRAMS = 6,
    TOTAL = 11,
};
static const char* const names[] = {
    "st",
    "bz",
    "zl",
    "rad",
    "link",
    "lua",
    "arithmetic",
    "calls",
    "closures",
    "strings",
    "tables",
};

typedef struct Measure Measure;
struct Measure
{
    double x[METRICS];
};
static Measure observations[MAX_ARMS][TOTAL][LAYOUTS][ROUNDS];
static Measure medians[MAX_ARMS][TOTAL][LAYOUTS];
static Measure means[MAX_ARMS][TOTAL];
static bool present[MAX_ARMS][TOTAL][LAYOUTS][ROUNDS];
static const char* labels[MAX_ARMS];
static int arms;

static void check(bool valid, const char* reason)
{
    if (!valid)
    {
        fprintf(stderr, "%s\n", reason);
        exit(1);
    }
}

static FILE* open_out(const char* root, const char* file)
{
    char path[1024];
    check((size_t)snprintf(path, sizeof(path), "%s.%s.tsv", root, file) < sizeof(path), "long path");
    FILE* const output = fopen(path, "w");
    check(output != NULL, path);
    return output;
}

static int index_of(const char* const* list, const char* text, int length)
{
    int i = 0;
    while (i < length && strcmp(list[i], text) != 0)
    {
        i += 1;
    }
    check(i != length, text);
    return i;
}

static void read_all(void)
{
    char line[1024];
    while (fgets(line, sizeof(line), stdin))
    {
        char label[32];
        char workload[32];
        unsigned k;
        unsigned r;
        double v[17];
        const int n = sscanf(line, "%31s%31s%u%u%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf",
                             label, workload, &k, &r, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8,
                             v + 9, v + 10, v + 11, v + 12, v + 13, v + 14, v + 15, v + 16);
        check(n == 21 && k < LAYOUTS && r < ROUNDS, line);
        const int a = index_of(labels, label, arms);
        const int p = index_of(names, workload, TOTAL);
        check(p != PROGRAMS - 1 && !present[a][p][k][r] && v[0] > 0, "duplicate or invalid");
        Measure* const sample = &observations[a][p][k][r];
        present[a][p][k][r] = true;
        sample->x[0] = v[0];
        for (int j = 1; j < METRICS; j += 1)
        {
            const int pos = 2 + 3 * j;
            check(v[pos] > 0 && v[pos + 2] >= .995 * v[pos + 1] && v[pos + 1] > 0, "coverage");
            sample->x[j] = v[pos];
        }
    }
    check(!ferror(stdin), "input error");
}

static void calculate(void)
{
    for (int a = 0; a < arms; a += 1)
    {
        for (int p = TOTAL - 1; p >= 0; p -= 1)
        {
            for (int j = 0; j < METRICS; j += 1)
            {
                double logs = 0;
                for (int k = 0; k < LAYOUTS; k += 1)
                {
                    double total = 0;
                    if (p == PROGRAMS - 1)
                    {
                        for (int task = PROGRAMS; task < TOTAL; task += 1)
                        {
                            total += medians[a][task][k].x[j];
                        }
                    }
                    else
                    {
                        double low = DBL_MAX;
                        double high = 0;
                        for (int r = 0; r < ROUNDS; r += 1)
                        {
                            check(present[a][p][k][r], "missing observation");
                            const double v = observations[a][p][k][r].x[j];
                            total += v;
                            low = fmin(low, v);
                            high = fmax(high, v);
                        }
                        total = (total - low - high) * .5;
                    }
                    medians[a][p][k].x[j] = total;
                    logs += log(total);
                }
                means[a][p].x[j] = exp(logs / LAYOUTS);
            }
        }
    }
}

static void report(FILE* cells, FILE* summary, FILE* relative)
{
    fputs("arm\tworkload\tlayout\twall_ms\tcycles\tinstructions\tbranches\tmisses\tspeedup\n", cells);
    fputs("arm\tworkload\twall_ms\tcycles\tinstructions\tbranches\tmisses\tIPC\tMPKI\n", summary);
    fputs("arm\tworkload\tspeedup\tworst\tbest\tfaster_layouts\tlog_sd\twall_rel\tcycles_rel\tinst_rel\tbranch_rel\tmiss_rel\n", relative);
    for (int a = 0; a < arms; a += 1)
    {
        for (int p = 0; p <= TOTAL; p += 1)
        {
            const char* const name = p == TOTAL ? "six" : names[p];
            double low = DBL_MAX;
            double high = 0;
            double logs = 0;
            double squares = 0;
            int wins = 0;
            for (int k = 0; k < LAYOUTS; k += 1)
            {
                double v = 0;
                if (p == TOTAL)
                {
                    for (int u = 0; u < PROGRAMS; u += 1)
                    {
                        v += log(medians[0][u][k].x[0] / medians[a][u][k].x[0]);
                    }
                    v = exp(v / PROGRAMS);
                }
                else
                {
                    const double* const m = medians[a][p][k].x;
                    v = medians[0][p][k].x[0] / m[0];
                    fprintf(cells, "%s\t%s\t%d\t%.6f\t%.1f\t%.1f\t%.1f\t%.1f\t%.6f\n", labels[a], name, k,
                            m[0] * 1e-6, m[1], m[2], m[3], m[4], v);
                }
                low = fmin(low, v);
                high = fmax(high, v);
                wins += v > 1;
                logs += log(v);
                squares += log(v) * log(v);
            }
            if (p < TOTAL)
            {
                const double* const m = means[a][p].x;
                fprintf(summary, "%s\t%s\t%.6f\t%.1f\t%.1f\t%.1f\t%.1f\t%.5f\t%.5f\n", labels[a], name,
                        m[0] * 1e-6, m[1], m[2], m[3], m[4], m[2] / m[1], m[4] * 1000 / m[2]);
            }
            const double sd = sqrt(fmax(0, squares - logs * logs / LAYOUTS) / (LAYOUTS - 1));
            fprintf(relative, "%s\t%s\t%.6f\t%.6f\t%.6f\t%d\t%.6f", labels[a], name, exp(logs / LAYOUTS), low, high, wins, sd);
            for (int j = 0; j < METRICS; j += 1)
            {
                double relative_metric = 0;
                const int start = p == TOTAL ? 0 : p;
                const int end = p == TOTAL ? PROGRAMS : p + 1;
                for (int u = start; u < end; u += 1)
                {
                    relative_metric += log(means[a][u].x[j] / means[0][u].x[j]);
                }
                fprintf(relative, "\t%.6f", exp(relative_metric / (end - start)));
            }
            fputc('\n', relative);
        }
    }
}

int main(int argc, char** argv)
{
    check(argc >= 4 && argc - 2 <= MAX_ARMS, "usage: whole-report PREFIX BASE HEAD [ARM...]");
    arms = argc - 2;
    for (int a = 0; a < arms; a += 1)
    {
        labels[a] = argv[a + 2];
    }
    read_all();
    calculate();
    FILE* const cells = open_out(argv[1], "layouts");
    FILE* const summary = open_out(argv[1], "programs");
    FILE* const relative = open_out(argv[1], "relative");
    report(cells, summary, relative);
    check(fclose(cells) == 0 && fclose(summary) == 0 && fclose(relative) == 0, "write");
    return 0;
}
