// From profile/, check the three sets of 31 fresh-process pairs in stat.tsv and print each median.
// Subtract the paired hit count from the corresponding access count *before* sorting.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ROUNDS = 31, PER = 4, RAW = 12, ALL = RAW + 1 };

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

int main(void)
{
    static const char* const names[] = {
        "cycles:u", "instructions:u", "branches:u", "branch-misses:u",
        "cycles:u", "cycles:k", "minor-faults", "task-clock",
        "ic_tag_hit_miss.instruction_cache_miss:u", "op_cache_hit_miss.op_cache_miss:u",
        "l2_cache_req_stat.dc_access_in_l2:u", "l2_cache_req_stat.dc_hit_in_l2:u", "L2-data-misses",
    };
    double v[ALL][2][ROUNDS];
    for (unsigned i = 0; i < ROUNDS; ++i)
    {
        for (unsigned g = 0; g < RAW; g += PER)
        {
            for (unsigned j = 0; j < 2; ++j)
            {
                const unsigned a = j ^ (i & 1);
                for (unsigned k = g; k < g + PER; ++k)
                {
                    char line[512], arm[8], event[128], pct[16];
                    unsigned round;
                    if (!fgets(line, sizeof(line), stdin) ||
                        sscanf(line, "%u%7s%*s%127s%lf", &round, arm, event, &v[k][a][i]) != 4 ||
                        !strrchr(line, '\t') || sscanf(strrchr(line, '\t'), "%15s", pct) != 1 ||
                        round != i || strcmp(arm, a ? "head" : "base") || strcmp(event, names[k]) ||
                        strcmp(pct, "100.00") || v[k][a][i] <= 0.0)
                    {
                        abort();
                    }
                }
            }
        }
        for (unsigned a = 0; a < 2; ++a)
        {
            v[RAW][a][i] = v[10][a][i] - v[11][a][i];
        }
    }
    if (getchar() != EOF)
    {
        abort();
    }
    puts("set\tevent\tbase\thead\thead/base");
    for (unsigned k = 0; k < ALL; ++k)
    {
        qsort(v[k][0], ROUNDS, sizeof(double), compare);
        qsort(v[k][1], ROUNDS, sizeof(double), compare);
        const double base = v[k][0][ROUNDS / 2], head = v[k][1][ROUNDS / 2];
        printf("%u\t%s\t%.2f\t%.2f\t%.6f\n", (k == RAW ? k - 1 : k) / PER + 1, names[k], base, head, head / base);
    }
    return 0;
}
