// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Alternating AB/BA mechanistic checks. Timings used for decisions come
// from the independent placement runs. Also reads disqualifying probes.
#define main budget_main
#include "budget.c"
#undef main

enum { MaxArms = 24 };
static Series data[MaxArms][Projects][Groups];
static char arm[MaxArms][64];
static int count;
static unsigned seen[Projects][MaxArms];
static uint64_t sizes[Projects][MaxArms];
static char digest[Projects][65];

static int lookup(const char* label)
{
    int a = 0;
    while (a < count && strcmp(arm[a], label))
    {
        ++a;
    }
    insist(a < MaxArms && strlen(label) < sizeof(arm[a]), "arm");
    if (a == count)
    {
        strcpy(arm[count++], label);
    }
    return a;
}

static void group_rows(FILE* file, int m, int p, int a, const char* scope)
{
    Series* base = data[0][p];
    Series* test = data[a][p];
    const Row* work = &rows[m][p];
    insist(seen[p][0] && seen[p][a], "no preflight");
    for (int g = 0; g < Groups; ++g)
    {
        if (test[g].n > 0)
        {
            insist(base[g].n == test[g].n, "n");
            midpoints(&base[g]);
            midpoints(&test[g]);
            for (int j = 0; j < Values && names[g][j]; ++j)
            {
                const double b = base[g].mid[j];
                const double t = test[g].mid[j];
                const double d = t - b;
                fprintf(file, "%s\t%s\t%s\t%s\t%s\t%s\t%d\t%.2f\t%.2f\t%.2f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\n",
                        scope, mode[m], suite[p], arm[0], arm[a], names[g][j], test[g].n, b, t, d, b ? t/b : NAN,
                        d/work->source, d/work->w[Lex], d/work->w[Pp], t/work->source, t/work->w[Pp]);
            }
        }
    }
    if (base[Core].n && base[Cost].n)
    {
        const double delta_c = test[Cost].mid[0] - base[Cost].mid[0];
        printf("%-13s %-10s %7.4f / %7.4f  delta [K] %+9.1f cy %+9.1f kernel %+10.1f I %+8.1f misses %+8.1f L1I %+8.1f L1Df %+7.1f pf\n",
               arm[a], suite[p], test[Time].mid[0]/base[Time].mid[0], test[Cost].mid[0]/base[Cost].mid[0],
               delta_c/1e3, (test[Cost].mid[1] - base[Cost].mid[1])/1e3, (test[Core].mid[1]-base[Core].mid[1])/1e3,
               (test[Core].mid[3]-base[Core].mid[3])/1e3, (test[Fetch].mid[0]-base[Fetch].mid[0])/1e3,
               (test[Fill].mid[0]-base[Fill].mid[0])/1e3, test[Time].mid[1] - base[Time].mid[1]);
    }
}

static void study(FILE* out, const char* filename)
{
    memset(data, 0, sizeof(data));
    memset(seen, 0, sizeof(seen));
    memset(digest, 0, sizeof(digest));
    count = 0;
    const int m = strstr(filename, ".strict.") ? Strict : strstr(filename, ".cold.") ? Cold : Native;
    FILE* f = file_at("r", "data/%s", filename);
    char line[8192];
    char* v[20];
    int n = 0;
    while ((n = fields(f, line, v, 20)))
    {
        if (!strcmp(v[0], "sample"))
        {
            const int g = group_index(v, n);
            const int p = project(v[2]);
            const int a = lookup(v[3]);
            insist((m == Cold) == !strcmp(v[1], "cold") && number(v[6]) == (unsigned)(m == Cold ? units[p] : 1), "invocations");
            consume(&data[a][p][g], v, g);
        }
        else if (!strcmp(v[0], "files"))
        {
            const int a = lookup(v[3]);
            const int p = project(v[2]);
            insist(n == 8 && number(v[4]) == (unsigned)units[p] && strlen(v[7]) == 64, "files");
            ++seen[p][a];
            sizes[p][a] = number(v[6]);
            if (a == 0)
            {
                strcpy(digest[p], v[7]);
            }
            else
            {
                insist(sizes[p][a] == sizes[p][0] && (p == 7 || !strcmp(v[7], digest[p])), "unmatched observations");
            }
        }
    }
    fclose(f);
    insist(count > 1, "arms");
    for (int p = 0; p < Projects; ++p)
    {
        if (seen[p][0])
        {
            for (int a = 1; a < count; ++a)
            {
                group_rows(out, m, p, a, filename);
            }
        }
    }
}

int main(int argc, char** argv)
{
    for (int m = 0; m < Modes; ++m)
    {
        inventory(m);
    }
    FILE* out = file_at("w", "tables/deltas.tsv");
    fputs("run\tmode\tproject\tbase\thead\tmetric\tn\tbase_median\thead_median\tdifference\tratio\td_per_B\td_per_lex\td_per_pp\thead_per_B\thead_per_pp\n", out);
    for (int i = 1; i < argc; ++i)
    {
        study(out, argv[i]);
    }
    insist(argc > 1 && !fclose(out), "deltas");
    return 0;
}
