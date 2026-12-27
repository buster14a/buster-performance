// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Offline reconstruction of two 12-build comparisons from 8de00561c3.
// Input: raw/{plain,seeded}.txt from registers-closing, then FTLC raw/disp.raw.
// Keep scripts paired within a build. Report the two Lua estimands separately.
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    SCRIPTS = 5,
    PROGRAMS = 8,
    BUILDS = 12,
    ROUNDS = 9,
    ARMS = 2,
};

static const char* const names[PROGRAMS] = {
    "arithmetic",
    "calls",
    "closures",
    "strings",
    "tables",
    "st",
    "rad",
    "link",
};
static const char* const hashes[PROGRAMS] = {
    "ded0808e",
    "549e3114",
    "6f300952",
    "3288a509",
    "500cdac9",
    "265226b7",
    "d41d8cd9",
    "f0631dea",
};

typedef struct Observations Observations;
struct Observations
{
    double cycles[ROUNDS];
    double insns[ROUNDS];
};

static Observations samples[PROGRAMS][BUILDS][ARMS];
static double centers[PROGRAMS][BUILDS][ARMS][2];
static const char* path;
static int row;

static void require(bool valid, const char* reason)
{
    if (!valid)
    {
        fprintf(stderr, "%s line %d, %s\n", path, row, reason);
        exit(1);
    }
}

static int index_of(const char* name)
{
    int p = 0;
    while (p < PROGRAMS && strcmp(name, names[p]) != 0)
    {
        p += 1;
    }
    require(p < PROGRAMS, "unknown program");
    return p;
}

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

static double center(double* items, int n, bool median)
{
    double sum = 0.0;
    for (int i = 0; i < n; i += 1)
    {
        require(isfinite(items[i]) && items[i] > 0.0, "missing or invalid counter");
        sum += items[i];
    }
    if (median)
    {
        qsort(items, n, sizeof(double), compare);
    }
    return median ? items[n / 2] : sum / n;
}

static void record(int p, int seed, int a, int round, int count, double cycles, double insns)
{
    require(seed >= 1 && seed <= BUILDS && round >= 0 && round < count && a >= 0 && a < ARMS, "bad key");
    Observations* const s = &samples[p][seed - 1][a];
    require(s->cycles[round] == 0.0 && cycles > 0.0 && insns > 0.0, "duplicate or invalid sample");
    s->cycles[round] = cycles;
    s->insns[round] = insns;
}

static void read_rows(bool dispatch)
{
    memset(samples, 0, sizeof(samples));
    FILE* const file = fopen(path, "r");
    require(file != NULL, "open");
    int block = 0;
    bool active = false;
    const char prefix[] = "# rounds 3 seeds 1 2 3 4 5 6 7 8 9 10 11 12 T Q ";
    bool seen[2][BUILDS][ARMS] = { 0 };
    int rows = 0;
    char line[1024];
    while (fgets(line, sizeof(line), file) != NULL)
    {
        row += 1;
        require(strchr(line, '\n') != NULL, "short record");
        char program[64];
        char arm[16];
        char digest[32];
        int seed = 0;
        int round = -1;
        int status = -1;
        int end = 0;
        double cycles = 0.0;
        double insns = 0.0;
        if (dispatch && row == 1)
        {
            require(strcmp(line, "round\tarm\twall_ns\tuser_ns\tsys_ns\tcycles_u\tcycles_k\tinsns_u\tminflt\tmaxrss_kib\tstatus\n") == 0, "header");
        }
        else if (dispatch)
        {
            const int n = sscanf(line, "%d %63[^/]/%15[^@]@%d %*u %*u %*u %lf %*u %lf %*u %*u %d %n",
                                 &round, program, arm, &seed, &cycles, &insns, &status, &end);
            require(n == 7 && line[end] == '\0' && status == 0, "dispatch row");
            const int p = index_of(program);
            const int a = strcmp(arm, "each") == 0;
            require(p < SCRIPTS && (a || strcmp(arm, "one") == 0), "dispatch key");
            record(p, seed, a, round, ROUNDS, cycles, insns);
            rows += 1;
        }
        else if (strncmp(line, prefix, sizeof(prefix) - 1) == 0)
        {
            require(!active && block < 2, "extra block");
            block += 1;
            active = true;
        }
        else if (strncmp(line, "# end ", 6) == 0)
        {
            require(active && rows == block * 3 * BUILDS * PROGRAMS * ARMS, "short block");
            active = false;
        }
        else if (strncmp(line, "# files ", 8) == 0)
        {
            require(sscanf(line, "# files %15s %d 7b83b04f26cd af1a69130fb0 c5ebd4b12567 %n", arm, &seed, &end) == 2 &&
                    line[end] == '\0' && seed >= 1 && seed <= BUILDS && active, "output file receipt");
            const int a = strcmp(arm, "Q") == 0;
            require((a || strcmp(arm, "T") == 0) && !seen[block - 1][seed - 1][a], "file key");
            seen[block - 1][seed - 1][a] = true;
        }
        else
        {
            const int n = sscanf(line, "%63s %15s %d %d %lf %*u %lf %*u %31s %d %n",
                                 program, arm, &round, &status, &cycles, &insns, digest, &seed, &end);
            require(n == 8 && line[end] == '\0' && status == 0 && active && round >= 1 && round <= 3, "register row");
            const int a = strcmp(arm, "Q") == 0;
            const bool lua = strncmp(program, "lua.", 4) == 0;
            const int p = index_of(lua ? program + 4 : program);
            require(lua == (p < SCRIPTS), "register program");
            require(a || strcmp(arm, "T") == 0, "register arm");
            require(strcmp(digest, hashes[p]) == 0 || (p == 7 && strcmp(digest, "541e083a") == 0), "output digest");
            record(p, seed, a, (block - 1) * 3 + round - 1, 6, cycles, insns);
            rows += 1;
        }
    }
    require(!ferror(file) && fclose(file) == 0, "read error");
    const int programs = dispatch ? SCRIPTS : PROGRAMS;
    const int count = dispatch ? ROUNDS : 6;
    require(!active && rows == programs * ARMS * BUILDS * count, "short file");
    for (int p = 0; p < programs; p += 1)
    {
        for (int k = 0; k < BUILDS; k += 1)
        {
            for (int a = 0; a < ARMS; a += 1)
            {
                require(dispatch || (seen[0][k][a] && seen[1][k][a]), "missing output file");
                Observations* const s = &samples[p][k][a];
                centers[p][k][a][0] = center(s->cycles, count, dispatch);
                centers[p][k][a][1] = center(s->insns, count, dispatch);
            }
        }
    }
}

static void summarize(const char* kind, const char* program, int start, int count, bool geometric)
{
    double sum = 0.0;
    double sum_sq = 0.0;
    double low = INFINITY;
    double high = -INFINITY;
    double instr = 0.0;
    int wins = 0;
    for (int k = 0; k < BUILDS; k += 1)
    {
        double totals[ARMS][2] = { 0 };
        for (int p = start; p < start + count; p += 1)
        {
            for (int a = 0; a < ARMS; a += 1)
            {
                for (int m = 0; m < 2; m += 1)
                {
                    const double v = centers[p][k][a][m];
                    totals[a][m] += geometric ? log(v) / count : v;
                }
            }
        }
        const double ratio = geometric ? exp(totals[1][0] - totals[0][0]) : totals[1][0] / totals[0][0];
        const double insn_ratio = geometric ? exp(totals[1][1] - totals[0][1]) : totals[1][1] / totals[0][1];
        const double pct = 100.0 * (ratio - 1.0);
        sum += pct;
        sum_sq += pct * pct;
        low = fmin(low, pct);
        high = fmax(high, pct);
        instr += 100.0 * (insn_ratio - 1.0);
        wins += pct < 0;
    }
    const double se = sqrt(fmax(0.0, sum_sq - sum * sum / BUILDS) / ((BUILDS - 1) * BUILDS));
    printf("%s\t%s\t%.5f\t%.5f\t%.5f\t%.5f\t%d\t%.5f\n", kind, program,
           sum / BUILDS, se, low, high, wins, instr / BUILDS);
}

int main(int argc, char** argv)
{
    path = argv[0];
    require(argc == 4, "expected plain.txt seeded.txt disp.raw");
    const char* const labels[] = {
        "plain",
        "seeded",
        "dispatch",
    };
    puts("series\tworkload\tcycles_pct\tse_pp\tlow_pct\thigh_pct\twins_12\tinstructions_pct");
    for (int i = 0; i < 3; i += 1)
    {
        path = argv[i + 1];
        row = 0;
        const bool dispatch = i == 2;
        read_rows(dispatch);
        for (int p = 0; p < (dispatch ? SCRIPTS : PROGRAMS); p += 1)
        {
            summarize(labels[i], names[p], p, 1, false);
        }
        summarize(labels[i], "lua-sum", 0, SCRIPTS, false);
        summarize(labels[i], "lua-geo", 0, SCRIPTS, true);
    }
    return 0;
}
