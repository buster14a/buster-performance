// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Split the cold times by input class, preserving within-run covariance.
// The class of an input is determined by the unmodified compiler.
#include "read.h"

enum { PadCount = 16, Rounds = 128, Exes = 32, MaxFiles = 1336, Tiers = 5, Bands = 6, Classes = Tiers + Bands,
       Rows = MaxFiles + Classes, Width = 32 };

static const char* const descriptions[Classes] = {
    "all", "tiny", "medium", "dense", "large",
    "0-63", "64-511", "512-4095", "4096-32767", "32768-262143", "262144+"
};

typedef struct Group Group;
struct Group
{
    char name[256];
    int tier;
    int by_pp;
    int files;
    uint64_t pp;
    uint64_t headers;
    uint64_t object;
    double sum_ns[2];
    double faults[2];
    double worst;
    double best;
    int wins;
};

static Group groups[3][Rows];
static uint64_t ns[Exes][Rounds][Rows];
static uint64_t faults[Exes][Rows];
static int count[Exes];
static int seen[3][PadCount];
static int np[3];

static void reference(void)
{
    FILE* pages = file_at("r", "data/mcstock.pages");
    FILE* details = file_at("r", "data/cold.work");
    char a[8192];
    char b[8192];
    char* x[Width];
    char* y[Width];
    for (int p = 2; p < 5; ++p)
    {
        Group* const cases = groups[p - 2];
        for (int u = 0; u < units[p]; ++u)
        {
            insist(fields(pages, a, x, Width) == 25 && fields(details, b, y, Width) == 23 &&
                   !strcmp(x[0], "page") && !strcmp(y[0], "work") && !strcmp(x[1], y[1]) &&
                   number(x[23]) == number(y[16]), "page and input inventory");
            Group* row = &cases[u];
            insist(strlen(x[1]) < sizeof(row->name), "object name");
            strcpy(row->name, x[1]);
            const unsigned flags = (unsigned)number(x[2]);
            row->tier = (flags & 2) ? 1 : (flags & 128) ? 3 : (flags & 4) ? 2 : 4;
            row->headers = number(y[2]);
            row->pp = number(y[6]);
            row->object = number(y[16]);
            row->files = 1;
            int k = 0;
            while (k < Bands - 1 && row->pp >= (64u << (k * 3u)))
            {
                ++k;
            }
            row->by_pp = Tiers + k;
            const int classes[] = { 0, row->tier, row->by_pp };
            for (int i = 0; i < 3; ++i)
            {
                Group* g = &cases[units[p] + classes[i]];
                ++g->files;
                g->pp += row->pp;
                g->object += row->object;
                g->headers += row->headers;
            }
        }
    }
    insist(!fields(pages, a, x, Width) && !fields(details, b, y, Width), "unread inventory");
    fclose(pages);
    fclose(details);
}

static void finish(int p, int pad, int copies)
{
    const int row = p - 2;
    insist(p >= 2 && p < 5 && copies > 0 && copies % 4 == 0 && count[0] > 0 && np[row] < PadCount, "comparison");
    for (int i = 0; i < np[row]; ++i)
    {
        insist(seen[row][i] != pad, "duplicate placement");
    }
    seen[row][np[row]++] = pad;
    const int rounds = count[0];
    for (int k = 0; k < copies; ++k)
    {
        insist(count[k] == rounds, "incomplete round");
    }
    for (int i = 0; i < units[p] + Classes; ++i)
    {
        Group* g = &groups[row][i];
        double sum[2] = { 0 };
        if (g->files)
        {
            for (int k = 0; k < copies; ++k)
            {
                double series[Rounds];
                for (int j = 0; j < rounds; ++j)
                {
                    series[j] = (double)ns[k][j][i];
                }
                const int arm = (k & 3) == 1 || (k & 3) == 2;
                sum[arm] += quantile(series, rounds, 0.5) * 2. / copies;
                g->faults[arm] += faults[k][i] * 2. / (copies * rounds);
            }
            const double ratio = sum[1] / sum[0];
            g->wins += ratio < 1.;
            g->worst = fmax(g->worst, ratio);
            g->best = np[row] == 1 ? ratio : fmin(g->best, ratio);
            g->sum_ns[0] += sum[0];
            g->sum_ns[1] += sum[1];
        }
    }
    memset(faults, 0, sizeof(faults));
    memset(count, 0, sizeof(count));
}

static void verify_series(const char* stem)
{
    FILE* log = file_at("r", "data/%s.units", stem);
    FILE* pair = file_at("r", "data/%s.pair", stem);
    char a[8192];
    char b[8192];
    char* x[Width];
    char* y[Width];
    int p = -1;
    int pad = -1;
    int copies = 0;
    int width;
    while ((width = fields(pair, a, x, Width)))
    {
        if (!strcmp(x[0], "pair"))
        {
            insist(width == 20 && !strcmp(x[1], "cold") && !strcmp(x[5], "time"), "cold time row");
            const int task = project(x[2]);
            const int where = (int)number(x[3]);
            insist(task >= 2 && task < 5 && number(x[10]) == (unsigned)units[task], "unit list");
            if (task != p || where != pad)
            {
                if (p >= 0)
                {
                    finish(p, pad, copies);
                }
                p = task;
                pad = where;
                copies = 0;
            }
            const int round = (int)number(x[6]);
            const int j = (int)number(x[7]);
            const int rep = (int)number(x[9]);
            insist(j >= 0 && j < Exes && (rep == 0 || rep == 1) && round == count[j] && round < Rounds, "replication");
            insist(fields(log, b, y, Width) == 7 && !strcmp(y[0], "unit") && !strcmp(y[1], x[2]) &&
                   !strcmp(y[2], x[3]) && !strcmp(y[3], x[6]) && !strcmp(y[4], x[7]) &&
                   !strcmp(y[5], x[9]) && !strcmp(y[6], x[10]), "sequence");
            uint64_t total = 0;
            uint64_t sum = 0;
            uint64_t peak = 0;
            uint64_t* times = ns[j][round];
            if (rep)
            {
                memset(times + units[p], 0, Classes * sizeof(*times));
            }
            for (int u = 0; u < units[p]; ++u)
            {
                insist(fields(log, b, y, Width) == 3, "missing unit");
                const uint64_t t = number(y[0]);
                const uint64_t f = number(y[1]);
                const uint64_t rss = number(y[2]);
                insist(t > 0, "wall time");
                total += t;
                sum += f;
                peak = peak > rss ? peak : rss;
                if (rep)
                {
                    times[u] = t;
                    faults[j][u] += f;
                    const Group* g = &groups[p - 2][u];
                    const int classes[] = { 0, g->tier, g->by_pp };
                    for (int i = 0; i < 3; ++i)
                    {
                        times[units[p] + classes[i]] += t;
                        faults[j][units[p] + classes[i]] += f;
                    }
                }
            }
            insist(total == number(x[11]) && sum == number(x[12]) && peak == number(x[13]), "bad aggregate");
            count[j] += rep;
            copies = copies > j ? copies : j + 1;
        }
        else
        {
            insist(!strcmp(x[0], "files") || !strncmp(x[0], "inputs of ", 10), x[0]);
        }
    }
    insist(p >= 0 && !fields(log, b, y, Width), "incomplete per-unit log");
    finish(p, pad, copies);
    fclose(log);
    fclose(pair);
}

static void print_totals(FILE* units_out, FILE* classes, int p)
{
    Group* const cases = groups[p - 2];
    const int n = np[p - 2];
    for (int u = 0; u < units[p]; ++u)
    {
        Group* g = &cases[u];
        fprintf(units_out, "%s\t%d\t%s\t%s\t%lu\t%lu\t%lu\t%d\t%d\t%.5f\t%.5f\t%.7f\t%.7f\t%.7f\t%.4f\t%.4f\n",
                suite[p], u, g->name, descriptions[g->tier], g->pp, g->headers, g->object, n, g->wins,
                g->sum_ns[0] / (n * 1e3), g->sum_ns[1] / (n * 1e3), g->sum_ns[0] / g->sum_ns[1],
                g->best, g->worst, g->faults[0] / n, g->faults[1] / n);
    }
    for (int k = 0; k < Classes; ++k)
    {
        Group* all = &cases[units[p] + k];
        if (all->files)
        {
            double ratios[MaxFiles];
            int i = 0;
            int faster = 0;
            int slower = 0;
            int won = 0;
            int consistent = 0;
            for (int u = 0; u < units[p]; ++u)
            {
                const Group* g = &cases[u];
                if (!k || g->tier == k || g->by_pp == k)
                {
                    const double ratio = g->sum_ns[1] / g->sum_ns[0];
                    faster += ratio < .95;
                    slower += ratio > 1.05;
                    won += ratio < 1.;
                    consistent += g->wins == n;
                    ratios[i++] = ratio;
                }
            }
            insist(i == all->files, "group size");
            const double p10 = quantile(ratios, i, .10);
            const double p50 = quantile(ratios, i, .50);
            const double p90 = quantile(ratios, i, .90);
            fprintf(classes, "%s\t%s\t%d\t%lu\t%lu\t%lu\t%d\t%d\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.3f\t%.3f"
                             "\t%d\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\n",
                    suite[p], descriptions[k], i, all->pp, all->headers, all->object, n, all->wins,
                    all->sum_ns[0] / (n * 1e6), all->sum_ns[1] / (n * 1e6), all->sum_ns[0] / all->sum_ns[1],
                    all->best, all->worst, all->faults[0] / n, all->faults[1] / n,
                    won, consistent, faster, slower, p10, p50, p90);
        }
    }
}

int main(int argc, char** argv)
{
    insist(argc >= 3, "classes NAME STEM...");
    reference();
    for (int i = 2; i < argc; ++i)
    {
        verify_series(argv[i]);
    }
    FILE* detail = file_at("w", "tables/%s.units.tsv", argv[1]);
    FILE* totals = file_at("w", "tables/%s.classes.tsv", argv[1]);
    fputs("project\tordinal\tobject\ttier\tpp\theaders\telf_B\tpads\twins\tbase_us\thead_us\tspeedup\tbest_ratio"
          "\tworst_ratio\tbase_faults\thead_faults\n", detail);
    fputs("project\tclass\tunits\tpp\theaders\telf_B\tpads\twins\tbase_ms\thead_ms\tspeedup\tbest_ratio\tworst_ratio"
          "\tbase_faults\thead_faults\tunits_won\tall_pads_win\tgt5_faster\tgt5_slower\tunit_p10\tunit_p50\tunit_p90\n", totals);
    int total = 0;
    for (int p = 2; p < 5; ++p)
    {
        if (np[p - 2])
        {
            print_totals(detail, totals, p);
            total += units[p];
        }
    }
    insist(total > 0 && !ferror(detail) && !ferror(totals) && !fclose(detail) && !fclose(totals), "outputs");
    printf("Per-file results checked for %d units.\n", total);
    return 0;
}
