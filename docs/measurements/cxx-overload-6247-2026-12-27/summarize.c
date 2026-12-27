// Validate one complete capture and report the median of eight placement
// medians. Keep each counter separate, including the direct combined pass.
#include <err.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    Units = 5,
    Stages = 4,
    Pads = 8,
    Rounds = 9,
    Counters = 3,
    Groups = 5
};

static const char *units[] =
{
    "containers",
    "regex",
    "ranges",
    "llvm",
    "json"
};

static const char *stages[] =
{
    "deduce",
    "convert",
    "rank",
    "all"
};

static const char *groups[] =
{
    "mask",
    "multi",
    "deduction",
    "attempt",
    "warm"
};

typedef struct Coverage Coverage;
struct Coverage
{
    unsigned total;
    unsigned choices;
    unsigned n[Groups];
};

typedef struct Measurements Measurements;
struct Measurements
{
    double value[Counters][Pads][Rounds];
    double mid[Counters];
};

static Coverage coverage[Units];
static Measurements data[Groups][Units][Stages];
static uint64_t address[Stages];

static void check(int ok, const char *file, int row)
{
    if (!ok)
    {
        errx(1, "%s row %d invalid", file, row);
    }
}

static FILE *open_file(const char *file)
{
    FILE *f = fopen(file, "r");
    if (!f)
    {
        err(1, "%s", file);
    }
    return f;
}

static int find(const char *name, const char **names, int count)
{
    int i = 0;
    while (i < count && strcmp(names[i], name))
    {
        ++i;
    }
    return i;
}

static void read_coverage(void)
{
    const char *path = "coverage.tsv";
    FILE *f = open_file(path);
    char line[512];
    check(fgets(line, sizeof(line), f) != NULL, path, 1);
    for (int i = 0; i < Units; ++i)
    {
        Coverage *c = &coverage[i];
        char name[32];
        unsigned skipped;
        check(fgets(line, sizeof(line), f) != NULL, path, i + 2);
        int fields = sscanf(line, "%31s %u %u %u %u %u %u %*u %*u %*u %*u %*u %*u %*u %u",
                            name, &c->total, &c->n[0], &skipped, &c->n[3], &c->n[1], &c->n[2], &c->choices);
        check(fields == 8 && !strcmp(name, units[i]) && c->choices && skipped && c->total == skipped + c->n[0], path, i + 2);
        c->n[4] = c->n[0];
    }
    check(fgetc(f) == EOF && !ferror(f), path, Units + 2);
    fclose(f);
}

static void read_capture(int group, int place)
{
    char path[128];
    snprintf(path, sizeof(path), "raw/%s-%d.tsv", groups[group], place * 528);
    FILE *f = open_file(path);
    char line[512];
    int row = 0;
    int full = group == 0 || group == 4;
    while (fgets(line, sizeof(line), f))
    {
        ++row;
        char unit[32];
        char stage[32];
        unsigned pad;
        unsigned round;
        unsigned n;
        unsigned passes;
        unsigned cpu;
        uint64_t counter[Counters];
        uint64_t enabled;
        uint64_t running;
        uint64_t pc;
        int end = -1;
        int fields = sscanf(line, "pmu %31s %u %u %31s %u %u %" SCNu64 " %" SCNu64 " %" SCNu64
                            " %" SCNu64 " %" SCNu64 " %u 0x%" SCNx64 "%n",
                            unit, &pad, &round, stage, &n, &passes, &counter[0], &counter[1], &counter[2],
                            &enabled, &running, &cpu, &pc, &end);
        check(fields == 13 && end > 0 && !strcmp(line + end, "\n"), path, row);
        int u = find(unit, units, Units);
        int s = find(stage, stages, Stages);
        check(u < Units && s < Stages && (full || s == 3) && round >= 1 && round <= Rounds, path, row);
        check(n && n == coverage[u].n[group] && passes == (group == 4 ? 1 + 8191 / n : 1), path, row);
        check(pad == place * 528u && cpu == 2 && running && running == enabled && counter[0] && counter[1], path, row);
        if (!address[s])
        {
            address[s] = pc;
        }
        check(pc && pc == address[s] + pad && !data[group][u][s].value[0][place][round-1], path, row);
        for (int k = 0; k < Counters; ++k)
        {
            data[group][u][s].value[k][place][round-1] = (double)counter[k] / n / passes;
        }
    }
    check(!ferror(f) && row == Rounds * Units * (full ? Stages : 1), path, row);
    fclose(f);
}

static int order(const void *pa, const void *pb)
{
    double a = *(const double *)pa;
    double b = *(const double *)pb;
    return (a > b) - (a < b);
}

static void summarize(int g, int u, int s)
{
    Measurements *m = &data[g][u][s];
    printf("%s\t%s\t%s\t%u", groups[g], units[u], stages[s], coverage[u].n[g]);
    for (int k = 0; k < Counters; ++k)
    {
        double medians[Pads];
        for (int pad = 0; pad < Pads; ++pad)
        {
            double *v = m->value[k][pad];
            qsort(v, Rounds, sizeof(*v), order);
            medians[pad] = v[Rounds / 2];
        }
        qsort(medians, Pads, sizeof(*medians), order);
        m->mid[k] = (medians[Pads / 2 - 1] + medians[Pads / 2]) * 0.5;
        printf("\t%.4f\t%.4f\t%.4f", m->mid[k], medians[0], medians[Pads - 1]);
    }
    puts("");
}

int main(void)
{
    read_coverage();
    for (int g = 0; g < Groups; ++g)
    {
        for (int p = 0; p < Pads; ++p)
        {
            read_capture(g, p);
        }
    }
    puts("group\tunit\tstage\trows\tcycles\tcycles_min\tcycles_max\tinsns\tinsns_min\tinsns_max\tbranch_misses\tmiss_min\tmiss_max");
    for (int g = 0; g < Groups; ++g)
    {
        for (int u = 0; u < Units; ++u)
        {
            for (int s = g == 0 || g == 4 ? 0 : 3; s < Stages; ++s)
            {
                summarize(g, u, s);
            }
        }
    }
    // Amortize the attempt pass over every X0 call, including zero work
    // for the lists and over-limit cases filtered before the kernels.
    fprintf(stderr, "unit\tchoices\tcovered_cycles\tattempt_cycles_per_input\troom_per_unsupported\tcovered_Mcycles\tattempt_Mcycles\tplus_1000_Mcycles\n");
    for (int i = 0; i < Units; ++i)
    {
        Coverage c = coverage[i];
        double covered = data[0][i][3].mid[0];
        double cost = data[3][i][3].mid[0] * c.n[3] / c.total;
        double miss = 1.0 - (double)c.n[0] / c.total;
        double scale = c.choices * 1e-6;
        fprintf(stderr, "%s\t%u\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\n", units[i], c.choices, covered,
                cost, (500.0 - cost) / miss, covered * scale, cost * scale, (cost + 1000 * miss) * scale);
    }
    return ferror(stdout) || ferror(stderr);
}
