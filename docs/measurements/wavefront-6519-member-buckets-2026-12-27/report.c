// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Verify the raw rounds before taking medians. Keep each project's two
// copies separate through the reduction. Sum project times within a pad.
#include "read.h"

enum { Pads = 4, Arms = 4, Rounds = 8, Rows = Projects + 2, Dense = 4, Modes = 5 };
static const int pad[] = { 0, 528, 1584, 3232 };
static const char* const arm[] = { "od", "of", "cd", "cf" };
static const char* const mode[] = { "fresh", "new", "native", "independent", "dense" };

typedef struct Result Result;
struct Result
{
    double ms[2][2]; // copy, repeat
    double faults;
    double rss;
};
static Result results[Modes][Rows][Arms][Pads];
static char sha[Modes][Projects][65];

// Keep the dense header separate from all published corpus sums.
static int project_id(int m, const char* label)
{
    const bool dense = m == Dense;
    insist(!dense || !strcmp(label, "dense"), "dense input");
    return dense ? 0 : project(label);
}

static void read_pad(int m, int d)
{
    FILE* f = file_at("r", "raw/%s-%d.tsv", mode[m], pad[d]);
    const int rounds = m == 1 ? 4 : Rounds;
    const bool cold = m < 2 || m == Dense;
    const char* kind = cold ? "cold" : "batch";
    char line[8192];
    char* v[20];
    bool seen[Projects] = { false };
    while (fields(f, line, v, 20))
    {
        insist(!strncmp(line, "inputs of ", 10), "corpus marker");
        int p = -1;
        char names[Arms][32];
        for (int a = 0; a < Arms; a += 1)
        {
            snprintf(names[a], sizeof(names[a]), "%s%s-%d", m == 3 ? "i" : "", arm[a], pad[d]);
            insist(fields(f, line, v, 20) == 8 && !strcmp(v[0], "files") && !strcmp(v[1], kind), "missing digest");
            if (a == 0)
            {
                p = project_id(m, v[2]);
                insist(!seen[p] && (cold || units[p] > 1), "unexpected project");
                seen[p] = true;
            }
            insist(project_id(m, v[2]) == p && !strcmp(v[3], names[a]) && number(v[4]) == (unsigned)units[p], "driver");
            insist(strlen(v[7]) == 64 && number(v[6]) > 0, "empty objects");
            if (!sha[m][p][0])
            {
                strcpy(sha[m][p], v[7]);
            }
            insist(!strcmp(sha[m][p], v[7]), "byte difference across arms or placements");
            if (m == 1 || m == 2 || m == 3)
            {
                insist(!strcmp(sha[0][p], v[7]), "changes with destination policy or list mode");
            }
        }
        double x[Arms][2][2][Rounds];
        for (int r = 0; r < rounds; r += 1)
        {
            static const unsigned offsets[] = { 0, 1, 3, 2, 2, 3, 1, 0 };
            for (unsigned k = 0u; k < 8u; k += 1u)
            {
                const unsigned a = (offsets[k] + r) & 3u;
                Result* const result = &results[m][p][a][d];
                for (unsigned j = 0u; j < 2u; j += 1u)
                {
                    insist(fields(f, line, v, 20) == 12 && !strcmp(v[0], "run") && !strcmp(v[1], kind), "sample");
                    insist(project_id(m, v[2]) == p && !strcmp(v[3], names[a]) && number(v[4]) == (unsigned)r &&
                           number(v[5]) == k && number(v[6]) == a + (k & 4u) && number(v[7]) == j, "order");
                    insist(number(v[8]) == (cold ? (unsigned)units[p] : 1u) && number(v[9]) > 0, "work");
                    x[a][k >> 2][j][r] = number(v[9]) / 1e6;
                    if (j == 1u)
                    {
                        result->faults += number(v[10]) / (2. * rounds);
                        result->rss += number(v[11]) / (2. * rounds);
                    }
                }
            }
        }
        insist(fields(f, line, v, 20) == 8 && !strcmp(v[0], "files") && !strcmp(v[3], "last") &&
               project_id(m, v[2]) == p && !strcmp(v[7], sha[m][p]), "last digest");
        for (int a = 0; a < Arms; a += 1)
        {
            Result* const result = &results[m][p][a][d];
            for (int c = 0; c < 2; c += 1)
            {
                for (int rep = 0; rep < 2; rep += 1)
                {
                    result->ms[c][rep] = quantile(x[a][c][rep], rounds, .5);
                }
            }
        }
    }
    insist(fclose(f) == 0, "file");
    for (int p = 0; p < (m == Dense ? 1 : Projects); p += 1)
    {
        insist(seen[p] == (cold || units[p] > 1), "incomplete pad");
        if (m == Dense)
        {
            continue;
        }
        for (int a = 0; a < Arms; a += 1)
        {
            if (!seen[p])
            {
                results[m][p][a][d] = results[0][p][a][d];
            }
            const Result* r = &results[m][p][a][d];
            for (int s = units[p] > 1 ? Projects : Projects + 1; s < Rows; s += 1)
            {
                Result* total = &results[m][s][a][d];
                total->faults += r->faults;
                for (int c = 0; c < 2; c += 1)
                {
                    for (int j = 0; j < 2; j += 1)
                    {
                        total->ms[c][j] += r->ms[c][j];
                    }
                }
            }
        }
    }
}

static void summarize(FILE* out, FILE* detail, int m, int p, int a, int b)
{
    const char* label = m == Dense ? "memb_sat" : p < Projects ? suite[p] : p == Projects ? "lists" : "all";
    double ms[2][Pads];
    double total[2] = { 0 };
    double first[2] = { 0 };
    double bias[2] = { 0 };
    double faults[2] = { 0 };
    double rss[2] = { 0 };
    unsigned wins = 0;
    double lo = 1e9;
    double hi = 0;
    for (int d = 0; d < Pads; d += 1)
    {
        for (int i = 0; i < 2; i += 1)
        {
            const Result* r = &results[m][p][i ? b : a][d];
            ms[i][d] = .5 * (r->ms[0][1] + r->ms[1][1]);
            total[i] += ms[i][d] / Pads;
            first[i] += .5 * (r->ms[0][0] + r->ms[1][0]) / Pads;
            bias[i] = fmax(bias[i], fabs(r->ms[0][1] / r->ms[1][1] - 1.));
            faults[i] += r->faults / Pads;
            rss[i] += r->rss / Pads;
        }
        const double speed = ms[0][d] / ms[1][d];
        wins += speed > 1.;
        lo = fmin(lo, speed);
        hi = fmax(hi, speed);
        fprintf(detail, "%s\t%s\t%s\t%s\t%d\t%.7f\t%.7f\t%.7f\t%.3f\t%.3f\n",
                mode[m], label, arm[a], arm[b], pad[d], ms[0][d], ms[1][d], speed,
                results[m][p][a][d].faults, results[m][p][b][d].faults);
    }
    // Enumerate all 4^4 ordered resamples, holding copies, arms and projects together.
    double dist[256];
    for (unsigned k = 0; k < 256; k += 1)
    {
        double base = 0.;
        double head = 0.;
        for (int j = 0; j < Pads; j += 1)
        {
            const unsigned d = (k >> (2 * j)) & 3u;
            base += ms[0][d];
            head += ms[1][d];
        }
        dist[k] = base / head;
    }
    const double q025 = quantile(dist, 256, .025);
    const double q975 = quantile(dist, 256, .975);
    fprintf(out, "%s\t%s\t%s\t%s\t%u\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.3f\t%.3f\t%.2f\t%.2f\n",
            mode[m], label, arm[a], arm[b], wins, total[0], total[1], total[0] / total[1], lo, hi, q025, q975,
            first[0] / first[1], bias[0], bias[1], faults[0], faults[1], rss[0], rss[1]);
}

int main(void)
{
    FILE* out = file_at("w", "timing.tsv");
    FILE* detail = file_at("w", "pads.tsv");
    fprintf(out, "mode\tproject\tbase\thead\twins\tbase_ms\thead_ms\tspeed\tmin\tmax\tp025\tp975\tfirst_speed\tmax_AA\tmax_BB\tbase_faults\thead_faults\tbase_peak_KiB\thead_peak_KiB\n");
    fprintf(detail, "mode\tproject\tbase\thead\tpad\tbase_ms\thead_ms\tspeed\tbase_faults\thead_faults\n");
    for (int m = 0; m < Modes; m += 1)
    {
        for (int d = 0; d < Pads; d += 1)
        {
            read_pad(m, d);
        }
        for (int p = 0; p < (m == Dense ? 1 : Rows); p += 1)
        {
            summarize(out, detail, m, p, 0, 1);
            summarize(out, detail, m, p, 2, 3);
            summarize(out, detail, m, p, 0, 2);
            summarize(out, detail, m, p, 1, 3);
            summarize(out, detail, m, p, 0, 3);
        }
    }
    insist(fclose(out) == 0 && fclose(detail) == 0, "close");
    return 0;
}
