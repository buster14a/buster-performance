// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read three independently ordered placements, three repetitions and two controls.
// Group the separate iconv process with its other 1,335 units.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { N = 15, ARMS = 3, FIELDS = 7, PROJECTS = 5 };
static const char* const names[] = { "sqlite3", "lua33", "raddbg", "musl", "iconv" };
static const char* const fields[] = { "units", "tokens", "rows", "cycles", "instructions", "branches", "misses" };
static double counts[PROJECTS][N][ARMS][FIELDS];
static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}
static double median(double* values)
{
    qsort(values, N, sizeof(double), compare);
    return values[N / 2];
}
static void require(int ok)
{
    if (!ok)
    {
        fputs("incomplete or invalid trial\n", stderr);
        exit(1);
    }
}
int main(int argc, char** argv)
{
    char line[2048], corpus[100], arm[100];
    int p = -1, r = -1, pad = -1, a = -1, runs = 0;
    require(argc == 3);
    while (fgets(line, sizeof(line), stdin))
    {
        if (sscanf(line, "RUN %d %99s %d %d %99s", &r, corpus, &pad, &a, arm) == 5)
        {
            require(p == -1 && r >= 0 && r < 5 && a >= 0 && a < ARMS && strcmp(arm, argv[a == 1 ? 2 : 1]) == 0);
            for (p = 0; p < PROJECTS && strcmp(names[p], corpus); p += 1) {}
            require(p < PROJECTS && (pad == 0 || pad == 512 || pad == 1024));
        }
        else if (strncmp(line, "B1PMU ", 6) == 0)
        {
            require(p >= 0);
            double* v = counts[p][r * 3 + pad / 512][a];
            double t = 0, u = 0;
            require(v[0] == 0 && sscanf(line + 6, "%lf%lf%lf%lf%lf%lf%lf%lf%lf", v, v + 1, v + 2, &t, &u,
                                          v + 3, v + 4, v + 5, v + 6) == 9);
            require(u == t && u > 0 && v[0] > 0 && v[1] > 0);
            p = -1;
            runs += 1;
        }
    }
    require(!ferror(stdin) && p == -1 && runs == N * ARMS * PROJECTS);
    puts("program\tfield\tmain\tcandidate\tpaired_diff\tcontrol_abs\tpaired_pct\twins\tworst_pct");
    for (p = 0; p < PROJECTS - 1; p += 1)
    {
        for (int j = 0; j <= FIELDS; j += 1)
        {
            double base[N], cand[N], diff[N], control[N], pct[N], worst = -1e20;
            int wins = 0;
            for (int k = 0; k < N; k += 1)
            {
                double x[3];
                for (a = 0; a < ARMS; a += 1)
                {
                    double* v = counts[p][k][a];
                    double* extra = counts[4][k][a];
                    const int col = j == FIELDS ? 3 : j;
                    x[a] = v[col] + (p == 3 ? extra[col] : 0);
                    if (j == FIELDS) x[a] /= v[1] + (p == 3 ? extra[1] : 0);
                }
                base[k] = (x[0] + x[2]) / 2;
                cand[k] = x[1];
                diff[k] = cand[k] - base[k];
                control[k] = fabs(x[0] - x[2]);
                pct[k] = 100 * diff[k] / base[k];
                if (pct[k] > worst) worst = pct[k];
                wins += diff[k] < 0;
            }
            printf("%s\t%s\t%.3f\t%.3f\t%+.3f\t%.3f\t%+.3f\t%d\t%+.3f\n", p == 3 ? "musl1336" : names[p],
                   j == FIELDS ? "cycles/token" : fields[j], median(base), median(cand), median(diff), median(control),
                   median(pct), wins, worst);
        }
    }
    return 0;
}
