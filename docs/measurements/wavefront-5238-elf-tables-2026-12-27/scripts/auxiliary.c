// Read the independent whole-command counters and the isolated table-loop diagnostic.
// Usage: scripts/auxiliary command KEY...   or   scripts/auxiliary energy
#define main stages_main
#include "summarize.c"
#undef main

enum
{
    COMMAND_PAIRS = 12,
    LOOP_PAIRS = 11,
    EVENTS = 5,
    PHASES = 4,
    METRICS = 4
};

typedef struct
{
    double v[2][COMMAND_PAIRS];
} Row;

static double center(double* x, int n)
{
    qsort(x, n, sizeof(double), order);
    return 0.5 * (x[(n - 1) / 2] + x[n / 2]);
}

static void show(Row* r, const char* key, const char* field, int n)
{
    double d[COMMAND_PAIRS];
    int lower = 0;
    for (int i = 0; i < n; i++)
    {
        d[i] = r->v[1][i] - r->v[0][i];
        lower += d[i] < 0;
    }
    const double med = center(d, n);
    printf("%s\t%s\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%d/%d\n", key, field, center(r->v[0], n), center(r->v[1], n),
           d[n / 4], med, d[3 * n / 4], lower, n);
}

static FILE* open_data(const char* root, const char* leaf, const char* ext)
{
    char path[4096];
    int n = snprintf(path, sizeof(path), "%s/%s.%s", root, leaf, ext);
    assert(n > 0 && (size_t)n < sizeof(path));
    FILE* f = fopen(path, "r");
    if (f == NULL)
    {
        perror(path);
        exit(1);
    }
    char header[1024];
    assert(fgets(header, sizeof(header), f));
    return f;
}

static void command(const char* root, const char* key)
{
    FILE* f = open_data(root, key, "csv");
    const char* events[] = { "cycles:u", "cycles:k", "instructions:u", "branch-misses:u", "r100001ea0:u", "cycles_total" };
    Row rows[EVENTS + 1] = { 0 };
    for (int i = 0; i < COMMAND_PAIRS; i++)
    {
        for (int j = 0; j < 2; j++)
        {
            int side = (i + j) % 2;
            for (int k = 0; k < EVENTS; k++)
            {
                char line[1024], arm[16], event[64];
                double count, ns, percent;
                int pair;
                assert(fgets(line, sizeof(line), f));
                assert(sscanf(line, "%d,%15[^,],%lf,,%63[^,],%lf,%lf", &pair, arm, &count, event, &ns, &percent) == 6);
                assert(pair == i && strcmp(arm, side ? "head" : "base") == 0 && strcmp(event, events[k]) == 0);
                assert(count > 0 && ns > 0 && percent >= 99.5);
                rows[k].v[side][i] = count;
            }
            rows[EVENTS].v[side][i] = rows[0].v[side][i] + rows[1].v[side][i];
        }
    }
    assert(fgetc(f) == EOF && !ferror(f));
    fclose(f);
    for (int k = 0; k <= EVENTS; k++)
    {
        show(&rows[k], key, events[k], COMMAND_PAIRS);
    }
}

static void energy(const char* root)
{
    FILE* f = open_data(root, "pulse", "tsv");
    const unsigned counts[] = { 1, 64, 1984, 2048 };
    const char* labels[] = { "first", "next64", "next1984", "last2048" };
    const char* fields[] = { "cycles", "insns", "ns", "pkg_uj" };
    Row rows[PHASES][METRICS] = { 0 };
    for (int i = 0; i < LOOP_PAIRS; i++)
    {
        for (int j = 0; j < 2; j++)
        {
            int side = (i + j) % 2;
            for (int k = 0; k < PHASES; k++)
            {
                char line[1024], arm[16];
                int pair, phase;
                unsigned warm, symbols, relocs, count;
                double values[METRICS];
                assert(fgets(line, sizeof(line), f));
                assert(sscanf(line, "%15[^-]-%d %u %u %u %d %u %lf %lf %lf %lf", arm, &pair, &warm, &symbols, &relocs, &phase,
                              &count, &values[0], &values[1], &values[2], &values[3]) == 11);
                assert(pair == i && strcmp(arm, side ? "head" : "base") == 0 && phase == k);
                assert(warm > 0 && symbols == 3913 && relocs == 34966 + 8706 && count == counts[k]);
                for (int t = 0; t < METRICS; t++)
                {
                    assert(t == 3 || values[t] > 0);
                    rows[k][t].v[side][i] = values[t];
                }
            }
        }
    }
    assert(fgetc(f) == EOF && !ferror(f));
    fclose(f);
    for (int k = 0; k < PHASES; k++)
    {
        for (int t = 0; t < METRICS; t++)
        {
            show(&rows[k][t], labels[k], fields[t], LOOP_PAIRS);
        }
    }
}

int main(int argc, char** argv)
{
    assert(argc >= 2);
    puts("series\tfield\tmedian_base\tmedian_head\tpaired_delta_q1\tpaired_delta_median\tpaired_delta_q3\tlower_in");
    if (argc == 2)
    {
        energy(argv[1]);
    }
    else
    {
        for (int i = 2; i < argc; i++)
        {
            command(argv[1], argv[i]);
        }
    }
    return 0;
}
