// Read unmodified buster-wf --perf-stages reports for each pair of processes.
// Usage: summarize DIR PAIRS KEYS...  (base and head alternate first in the measuring script)
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_PAIRS = 31,
    FIELDS = 13
};

static const char* const fields[FIELDS] = {
    "cycles_M", "insns_M", "ipc", "branches_M", "bmiss_K", "L1D_miss_K", "L1I_miss_K", "FE_NOOP_M", "BE_STAL_M",
    "L1D_load_M", "DTLB_miss_K", "OC_miss_M", "retired_ops_M"
};

typedef struct
{
    double values[FIELDS];
} Stage;

static Stage read_stage(const char* root, const char* key, const char* arm, int pair, const char* stage)
{
    char path[4096];
    int n = snprintf(path, sizeof(path), "%s/%s.%s.%d.stages", root, key, arm, pair);
    assert(n > 0 && (size_t)n < sizeof(path));
    FILE* file = fopen(path, "r");
    if (file == NULL)
    {
        perror(path);
        exit(1);
    }
    Stage result = { 0 };
    double* v = result.values;
    char line[2048];
    int pass = 0;
    while (fgets(line, sizeof(line), file))
    {
        char label[32];
        double a, b, c, d, e;
        int got = sscanf(line, "%31s %lf %lf %lf %lf %lf", label, &a, &b, &c, &d, &e);
        if (got > 0 && strcmp(label, stage) == 0)
        {
            assert(got == (pass == 0 ? 6 : 5));
            if (pass == 0)
            {
                v[0] = a;
                v[1] = b;
                v[2] = c;
                v[3] = d;
                v[4] = e;
            }
            else if (pass == 1)
            {
                v[5] = b;
                v[6] = c;
                v[9] = a;
                v[10] = d;
            }
            else
            {
                v[7] = b;
                v[8] = c;
                v[11] = a;
                v[12] = d;
            }
            pass++;
        }
    }
    assert(!ferror(file) && pass == 3 && v[0] > 0 && v[1] > 0);
    fclose(file);
    return result;
}

static int order(const void* a, const void* b)
{
    double x = *(const double*)a;
    double y = *(const double*)b;
    return (x > y) - (x < y);
}

int main(int argc, char** argv)
{
    assert(argc >= 4);
    int n = atoi(argv[2]);
    assert(n > 0 && n <= MAX_PAIRS && n % 2 == 1);
    const char* stages[] = { "ELF_WRITE", "LEX", "PP", "ENCODE", "SUM_STAGES" };
    puts("unit\tstage\tfield\tmedian_base\tmedian_head\tpaired_delta_q1\tpaired_delta_median\tpaired_delta_q3\tlower_in");
    for (int k = 3; k < argc; k++)
    {
        for (size_t i = 0; i < sizeof(stages) / sizeof(*stages); i++)
        {
            Stage base[MAX_PAIRS];
            Stage head[MAX_PAIRS];
            for (int j = 0; j < n; j++)
            {
                base[j] = read_stage(argv[1], argv[k], "base", j, stages[i]);
                head[j] = read_stage(argv[1], argv[k], "head", j, stages[i]);
            }
            for (size_t f = 0; f < FIELDS; f++)
            {
                double x[MAX_PAIRS];
                double y[MAX_PAIRS];
                double delta[MAX_PAIRS];
                int lower = 0;
                for (int j = 0; j < n; j++)
                {
                    x[j] = base[j].values[f];
                    y[j] = head[j].values[f];
                    delta[j] = y[j] - x[j];
                    lower += delta[j] < 0;
                }
                qsort(x, n, sizeof(double), order);
                qsort(y, n, sizeof(double), order);
                qsort(delta, n, sizeof(double), order);
                printf("%s\t%s\t%s\t%.3f\t%.3f\t%+.3f\t%+.3f\t%+.3f\t%d/%d\n", argv[k], stages[i], fields[f],
                       x[n / 2], y[n / 2], delta[n / 4], delta[n / 2], delta[3 * n / 4], lower, n);
            }
        }
    }
    return 0;
}
