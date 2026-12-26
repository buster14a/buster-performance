// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Comparisons on complete pads. Pure time series only. Read one or more
// disjoint records of the same experiment in one invocation.
#include "read.h"

enum { Pads = 16, Copies = 32, Trials = 128, Draws = 10000 };
typedef struct Slot Slot;
struct Slot
{
    double x[Trials];
    int n;
    double f;
    double rss;
};
typedef struct Pad Pad;
struct Pad
{
    unsigned number;
    int copies;
    int rounds;
    int hashes;
    char name[2][80];
    Slot slots[2][Copies];
    double mid[2][2];
    double faults[2];
    double rss[2];
    double bias[2];
};
static Pad pads[Projects][Pads];
static int np[Projects];
static char sha[Projects][65];
static char mode[12];
static uint32_t seed = 41;

static int sample(int n)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return (int)(((uint64_t)seed * (unsigned)n) >> 32);
}

static int arm(int j)
{
    return (j & 3) == 1 || (j & 3) == 2;
}

static void read_pairs(const char* path)
{
    FILE* f = file_at("r", "%s", path);
    char line[8192];
    char* v[24];
    int n = 0;
    Pad* current = NULL;
    int p = -1;
    while ((n = fields(f, line, v, 24)))
    {
        if (!strcmp(v[0], "files"))
        {
            insist(n == 8 && strlen(v[7]) == 64 && strlen(v[3]) < 80, "files");
            if (!*mode)
            {
                insist(strlen(v[1]) < sizeof(mode), "mode");
                strcpy(mode, v[1]);
            }
            p = project(v[2]);
            const char* pad = strrchr(v[3], '-');
            insist(pad && !strcmp(mode, v[1]) && number(v[4]) == (unsigned)units[p], "project");
            const unsigned id = (unsigned)number(pad + 1);
            if (!current || current->hashes == 2)
            {
                insist(np[p] < Pads, "pad limit");
                for (int j = 0; j < np[p]; ++j)
                {
                    insist(id != pads[p][j].number, "duplicate pad");
                }
                current = &pads[p][np[p]++];
                current->number = id;
            }
            insist(current->number == id && current == &pads[p][np[p]-1], "pair");
            strcpy(current->name[current->hashes++], v[3]);
            if (sha[p][0] == 0)
            {
                strcpy(sha[p], v[7]);
            }
            insist(!strcmp(sha[p], v[7]), "initial outputs differ");
        }
        else if (!strcmp(v[0], "pair"))
        {
            insist(n == 20 && current && p == project(v[2]) && !strcmp(mode, v[1]) && number(v[3]) == current->number &&
                   current->hashes == 2 && number(v[10]) == (!strcmp(mode, "cold") ? (unsigned)units[p] : 1u), "pair context");
            if (!strcmp(v[5], "time"))
            {
                int r = (int)number(v[6]);
                int j = (int)number(v[7]);
                int rep = (int)number(v[9]);
                insist(r >= 0 && r < Trials && j >= 0 && j < Copies && rep >= 0 && rep < 2 &&
                       !strcmp(v[4], current->name[arm(j)]), "pair sample");
                Slot* s = &current->slots[rep][j];
                insist(s->n == r, "rounds");
                s->x[s->n++] = (double)number(v[11]) / 1e6;
                s->f += number(v[12]);
                s->rss += number(v[13]);
                current->copies = j + 1 > current->copies ? j + 1 : current->copies;
            }
            else
            {
                insist(number(v[18]) > 0 && number(v[18]) == number(v[19]), "multiplexing");
            }
        }
        else
        {
            insist(!strncmp(line, "inputs of ", 10), line);
        }
    }
    fclose(f);
}

static void calculate(Pad* pad)
{
    insist(pad->hashes == 2 && pad->copies > 0 && pad->copies % 4 == 0, "missing data");
    pad->rounds = pad->slots[0][0].n;
    for (int k = 0; k < 2; ++k)
    {
        double lead[2] = { 0 };
        for (int j = 0; j < pad->copies; ++j)
        {
            Slot* s = &pad->slots[k][j];
            insist(s->n == pad->rounds, "incomplete pad");
            const double ms = quantile(s->x, s->n, 0.5) * 2. / pad->copies;
            const int a = arm(j);
            pad->mid[k][a] += ms;
            if (k == 1)
            {
                pad->faults[a] += s->f * 2. / pad->copies / pad->rounds;
                pad->rss[a] += s->rss * 2. / pad->copies / pad->rounds;
                if ((j & 3) < 2)
                {
                    lead[a] += ms;
                }
            }
        }
        if (k == 1)
        {
            for (int a = 0; a < 2; ++a)
            {
                pad->bias[a] = (pad->mid[k][a] - lead[a]) / lead[a];
            }
        }
    }
}

static double summary(FILE* out, FILE* detail, const char* run, int p, double* sum)
{
    double ms[2] = { 0 };
    double after[2] = { 0 };
    double faults[2] = { 0 };
    double rss[2] = { 0 };
    double bias[2] = { 0 };
    double best = 1e9;
    double worst = 0.;
    const int n = np[p];
    int wins = 0;
    for (int j = 0; j < n; ++j)
    {
        Pad* d = &pads[p][j];
        calculate(d);
        const double ratio = d->mid[1][1] / d->mid[1][0];
        best = fmin(best, ratio);
        worst = fmax(worst, ratio);
        wins += ratio < 1.;
        for (int a = 0; a < 2; ++a)
        {
            ms[a] += d->mid[1][a] / n;
            after[a] += d->mid[0][a] / n;
            faults[a] += d->faults[a] / n;
            rss[a] += d->rss[a] / n;
            bias[a] = fmax(bias[a], fabs(d->bias[a] - 1.));
        }
        fprintf(detail, "%s\t%s\t%s\t%u\t%d\t%d\t%.8f\t%.8f\t%.7f\t%.7f\t%.7f\t%.7f\t%.4f\t%.4f\t%.4f\t%.4f\t%s\n",
                run, mode, suite[p], d->number, d->rounds, d->copies / 2, d->mid[1][0], d->mid[1][1], ratio,
                d->mid[0][1] / d->mid[0][0], d->bias[0], d->bias[1], d->faults[0], d->faults[1], d->rss[0], d->rss[1], sha[p]);
    }

    // Resample complete placements, preserving all A/B copies in a block.
    // These are sensitivity quantiles within the tested layouts, not a
    // confidence statement about an untested population of machines.
    double dist[Draws];
    for (int i = 0; i < Draws; ++i)
    {
        double t[2] = { 0 };
        for (int j = 0; j < n; ++j)
        {
            Pad* d = &pads[p][sample(n)];
            t[0] += d->mid[1][0];
            t[1] += d->mid[1][1];
        }
        dist[i] = t[1] / t[0];
    }
    const double lo = quantile(dist, Draws, .025);
    const double hi = quantile(dist, Draws, .975);
    const double r = ms[1] / ms[0];
    fprintf(out, "%s\t%s\t%s\t%d\t%d\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.3f\t%.3f\t%.3f\t%.3f\n",
            run, mode, suite[p], n, wins, ms[0], ms[1], r, 1./r, best, worst, lo, hi, after[1]/after[0],
            bias[0], bias[1], faults[0], faults[1], rss[0], rss[1]);
    printf("%-13s %-9s %d/%d  %9.4f %9.4f  %.5f  %.4f..%.4f  all %.4f..%.4f  first %.4f  speed %.4f\n",
           run, suite[p], wins, n, ms[0], ms[1], r, lo, hi, best, worst, after[1]/after[0], 1./r);
    sum[0] += ms[0];
    sum[1] += ms[1];
    return 1./r;
}

int main(int argc, char** argv)
{
    insist(argc >= 3, "compare RUN data/FIRST.pair ...");
    for (int i = 2; i < argc; ++i)
    {
        read_pairs(argv[i]);
    }
    FILE* out = file_at("w", "tables/%s.tsv", argv[1]);
    FILE* detail = file_at("w", "tables/%s.pads.tsv", argv[1]);
    fprintf(out, "run\tmode\tproject\tpads\twins\tbase_ms\thead_ms\ttime_ratio\tspeedup\tmin_ratio\tmax_ratio\tp025\tp975\tfirst_ratio\tmax_AA\tmax_BB\tbase_faults\thead_faults\tbase_rss\thead_rss\n");
    fprintf(detail, "run\tmode\tproject\tpad\trounds\tcopies_per_arm\tbase_ms\thead_ms\ttime_ratio\tfirst_ratio\tAA\tBB\tbase_faults\thead_faults\tbase_rss\thead_rss\tsha256\n");
    double total[2] = { 0 };
    double log_ratio = 0.;
    int n = 0;
    for (int p = 0; p < Projects; ++p)
    {
        if (np[p])
        {
            log_ratio += log(summary(out, detail, argv[1], p, total));
            ++n;
        }
    }
    insist(n > 0 && fclose(out) == 0 && fclose(detail) == 0, "summary");
    printf("Across %d projects: geometric mean speed %.6fx. Sum %.5f -> %.5f ms (%.6fx).\n",
           n, exp(log_ratio / n), total[0], total[1], total[0] / total[1]);
    return 0;
}
