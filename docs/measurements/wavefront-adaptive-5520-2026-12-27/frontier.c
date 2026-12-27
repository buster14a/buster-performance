// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Aggregate #6092 watch receipts for #5520. Read from the record root.
// Reject missing, repeated and truncated observations before ranking any arm.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
#ifdef BUSTER_FOLLOW
    Arms = 2,
#else
    Arms = 10,
#endif
    Programs = 6,
    Runs = 10,
    Layouts = 8,
    Rounds = 4,
    Builds = 10,
    Metrics = 5,
    Units = 33,
};

static const char* const arms[Arms] = {
    "main",
#ifdef BUSTER_FOLLOW
    "p4",
#else
    "o0", "o1", "none", "p0", "p1", "p2", "p3", "p4", "p5",
#endif
};
static const char* const programs[Programs] = {
    "st", "lua", "bz", "zl", "rad", "link",
};
static const char* const runs[Runs] = {
    "st", "arithmetic", "calls", "closures", "strings", "tables", "bz", "zl", "rad", "link",
};
static const int counts[Programs] = {
    2, 33, 8, 16, 1, 1,
};
typedef struct Sample Sample;
struct Sample
{
    double value[Metrics];
};

static Sample runtime[Arms][Runs][Layouts][Rounds];
static Sample build[Arms][Programs][Builds];
static Sample sqlite[Arms][Builds];
static Sample elapsed[Arms][Programs][Layouts];
static Sample compiled[Arms][Programs];
static double bytes[Arms][Programs][Layouts];
static char units[Programs][Units][96];
static unsigned long long seen[Arms][Programs][Builds];

static void check(int ok, const char* detail)
{
    if (!ok)
    {
        fprintf(stderr, "Invalid or missing data near %s\n", detail);
        exit(1);
    }
}

static int find(const char* item, const char* const* names, int count)
{
    int i = 0;
    while (i < count && strcmp(names[i], item))
    {
        ++i;
    }
    check(i < count, item);
    return i;
}

static double number(const char* text)
{
    char* end;
    const double n = strtod(text, &end);
    check(end != text && !*end && isfinite(n) && n >= 0, text);
    return n;
}

static int index_of(const char* text, int limit)
{
    const double n = number(text);
    check(n < limit && (int)n == n, text);
    return (int)n;
}

static Sample receipt(char** fields)
{
    Sample s;
    s.value[0] = number(fields[0]) / 1e6;
    check(s.value[0] > 0, fields[0]);
    for (int i = 0; i < 4; ++i)
    {
        const double count = number(fields[5 + 3*i]);
        const double enabled = number(fields[6 + 3*i]);
        const double running = number(fields[7 + 3*i]);
        check(count && enabled && running >= 0.995 * enabled && running <= enabled, fields[5 + 3*i]);
        s.value[i+1] = count;
    }
    return s;
}

static void add(Sample* sum, Sample s)
{
    for (int m = 0; m < Metrics; ++m)
    {
        sum->value[m] += s.value[m];
    }
}

static void read_data(const char* path, int kind)
{
    FILE* f = fopen(path, "r");
    check(f != NULL, path);
    char line[2048];
    while (fgets(line, sizeof(line), f))
    {
        check(strchr(line, '\n') != NULL, path);
        char* field[23];
        int n = 0;
        for (char* t = strtok(line, "\t\n"); t; t = strtok(NULL, "\t\n"))
        {
            check(n < 23, path);
            field[n++] = t;
        }
        check(n == (kind == 0 ? 22 : kind == 1 ? 21 : 5), path);
        const int a = find(field[kind == 0 ? 2 : 0], arms, Arms);
        if (kind == 0)
        {
            check(!strcmp(field[0], "objects"), path);
            const int p = find(field[1], programs, Programs);
            const int r = index_of(field[3], Builds);
            int i = 0;
            while (i < counts[p] && units[p][i][0] && strcmp(units[p][i], field[4]))
            {
                ++i;
            }
            check(i < counts[p] && strlen(field[4]) < sizeof(units[p][i]), field[4]);
            strcpy(units[p][i], field[4]);
            const unsigned long long bit = 1ull << i;
            check(!(seen[a][p][r] & bit), path);
            seen[a][p][r] |= bit;
            const Sample s = receipt(field + 5);
            add(&build[a][p][r], s);
            if (p == 0 && !strcmp(field[4], "sqlite3"))
            {
                sqlite[a][r] = s;
            }
        }
        else if (kind == 1)
        {
            const int w = find(field[1], runs, Runs);
            const int k = index_of(field[2], Layouts);
            const int r = index_of(field[3], Rounds);
            check(!runtime[a][w][k][r].value[0], path);
            runtime[a][w][k][r] = receipt(field + 4);
        }
        else
        {
            const int p = find(field[1], programs, Programs);
            const int k = index_of(field[2], Layouts);
            check(!bytes[a][p][k], path);
            bytes[a][p][k] = number(field[3]);
        }
    }
    check(!ferror(f) && fclose(f) == 0, path);
}

static int compare(const void* lhs, const void* rhs)
{
    const double a = *(const double*)lhs;
    const double b = *(const double*)rhs;
    return (a > b) - (a < b);
}

static Sample median(const Sample* samples, int n)
{
    Sample result;
    for (int m = 0; m < Metrics; ++m)
    {
        double sorted[Builds];
        for (int i = 0; i < n; ++i)
        {
            sorted[i] = samples[i].value[m];
            check(sorted[i] > 0, "missing sample");
        }
        qsort(sorted, n, sizeof(double), compare);
        result.value[m] = (sorted[(n-1)/2] + sorted[n/2]) * 0.5;
    }
    return result;
}

static double geometric(double product, int n)
{
    return pow(product, 1.0 / n);
}

static double average(int a, int p, int metric)
{
    double product = 1;
    for (int k = 0; k < Layouts; ++k)
    {
        product *= metric == Metrics ? bytes[a][p][k] : elapsed[a][p][k].value[metric];
    }
    return geometric(product, Layouts);
}

static void collect(void)
{
    char path[128];
    for (int p = 0; p < Programs; ++p)
    {
        snprintf(path, sizeof(path), "data/%s.objects", programs[p]);
        read_data(path, 0);
    }
#ifdef BUSTER_FOLLOW
    read_data("data/extra.tsv", 1);
#else
    for (int k = 0; k < Layouts; ++k)
    {
        snprintf(path, sizeof(path), "data/run%d.tsv", k);
        read_data(path, 1);
    }
#endif
    for (int a = 0; a < Arms; ++a)
    {
        snprintf(path, sizeof(path), "data/%s.build", arms[a]);
        read_data(path, 2);
    }
    for (int a = 0; a < Arms; ++a)
    {
        for (int p = 0; p < Programs; ++p)
        {
            for (int r = 0; r < Builds; ++r)
            {
                check(seen[a][p][r] == (1ull << counts[p]) - 1, programs[p]);
            }
            compiled[a][p] = median(build[a][p], Builds);
            for (int k = 0; k < Layouts; ++k)
            {
                check(bytes[a][p][k] > 0, programs[p]);
                const int start = p < 2 ? p : p + 4;
                const int end = p == 1 ? 6 : start + 1;
                for (int w = start; w < end; ++w)
                {
                    add(&elapsed[a][p][k], median(runtime[a][w][k], Rounds));
                }
            }
        }
    }
}

static double cost[Arms];
static double quality[Arms];
static double size_ratio[Arms];
static double worst[Arms];
static double low[Arms];
static double high[Arms];

static double without_round(int a, int p, int skip)
{
    Sample samples[Builds - 1];
    int n = 0;
    for (int r = 0; r < Builds; ++r)
    {
        if (r != skip)
        {
            samples[n++] = build[a][p][r];
        }
    }
    return median(samples, n).value[0];
}

static void summarize(int a)
{
    double c = 1;
    double q = 1;
    double size = 1;
    for (int p = 0; p < Programs; ++p)
    {
        const double elapsed_ratio = average(a,p,0) / average(0,p,0);
        const double compile_ratio = compiled[a][p].value[0] / compiled[0][p].value[0];
        c *= compile_ratio;
        q *= elapsed_ratio;
        size *= average(a,p,Metrics) / average(0,p,Metrics);
        worst[a] = fmax(worst[a], elapsed_ratio);
        double lo = INFINITY;
        double hi = 0;
        for (int k = 0; k < Layouts; ++k)
        {
            const double t = elapsed[a][p][k].value[0] / elapsed[0][p][k].value[0];
            lo = fmin(lo,t);
            hi = fmax(hi,t);
        }
        printf("%s\t%s\t%.5f\t%.6f\t%.5f\t%.6f\t%.6f\t%.6f\t%.1f", arms[a], programs[p], compiled[a][p].value[0],
               compile_ratio, average(a,p,0), elapsed_ratio, lo, hi, average(a,p,Metrics));
        for (int m = 1; m < Metrics; ++m)
        {
            printf("\t%.0f\t%.0f", compiled[a][p].value[m], average(a,p,m));
        }
        putchar('\n');
    }
    cost[a] = geometric(c, Programs);
    quality[a] = geometric(q, Programs);
    size_ratio[a] = geometric(size, Programs);
    low[a] = INFINITY;
    for (int k = 0; k < Layouts; ++k)
    {
        double product = 1;
        for (int p = 0; p < Programs; ++p)
        {
            product *= elapsed[a][p][k].value[0] / elapsed[0][p][k].value[0];
        }
        const double omit = geometric(pow(quality[a], Layouts) / geometric(product, Programs), Layouts - 1);
        low[a] = fmin(low[a], omit);
        high[a] = fmax(high[a], omit);
    }
}

int main(void)
{
    collect();
    puts("arm\tprogram\tbuild_ms\tbuild_rel\trun_ms\trun_rel\tmin_rel\tmax_rel\ttext_B\tbuild_cyc\trun_cyc\tbuild_ins\trun_ins\tbuild_br\trun_br\tbuild_miss\trun_miss");
    for (int a = 0; a < Arms; ++a)
    {
        summarize(a);
    }
    puts("arm\tbuild_rel\trun_rel\ttext_rel\tworst_run\tloo_low\tloo_high\tsqlite3_ms\tsqlite3_cyc_u\tfrontier\tpolicies_only\tbuild_low\tbuild_high");
    for (int a = 0; a < Arms; ++a)
    {
        int dominated = 0;
        int by_policy = 0;
        for (int b = 0; b < Arms; ++b)
        {
            const int better = cost[b] <= cost[a] && quality[b] <= quality[a] && (cost[b] < cost[a] || quality[b] < quality[a]);
            dominated |= better;
            by_policy |= better && strcmp(arms[b], "p0");
        }
        double min_build = INFINITY;
        double max_build = 0;
        for (int r = 0; r < Builds; ++r)
        {
            double product = 1;
            for (int p = 0; p < Programs; ++p)
            {
                product *= without_round(a, p, r) / without_round(0, p, r);
            }
            const double value = geometric(product, Programs);
            min_build = fmin(min_build, value);
            max_build = fmax(max_build, value);
        }
        const Sample sql = median(sqlite[a], Builds);
        const char* const policy = !strcmp(arms[a], "p0") ? "control" : by_policy ? "no" : "yes";
        printf("%s\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.5f\t%.0f\t%s\t%s\t%.6f\t%.6f\n", arms[a], cost[a], quality[a], size_ratio[a],
               worst[a], low[a], high[a], sql.value[0], sql.value[1], dominated ? "no" : "yes", policy, min_build, max_build);
    }
    check(!ferror(stdout) && fflush(stdout) == 0, "output");
    return 0;
}
