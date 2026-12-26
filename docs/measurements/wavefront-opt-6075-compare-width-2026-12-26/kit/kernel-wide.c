// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// kernel-wide ARM ... < kernels.tsv. Compare a fixed amount of work per row.
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_ARMS = 12,
    KERNELS = 42,
#ifdef WF_FEWER
    LAYOUTS = WF_FEWER,
#else
    LAYOUTS = 8,
#endif
    ROUNDS = 4,
};

typedef struct Kernel Kernel;
struct Kernel
{
    char name[64];
    char group[64];
    char digest[64];
    int reps;
    double seconds[MAX_ARMS][LAYOUTS][ROUNDS];
};
static Kernel results[KERNELS];

static void check(int ok, const char* message)
{
    if (!ok)
    {
        fprintf(stderr, "invalid data %s\n", message);
        exit(1);
    }
}

static double midpoint(const Kernel* k, int arm, int place)
{
    double ordered[ROUNDS];
    for (int i = 0; i < ROUNDS; i += 1)
    {
        const double t = k->seconds[arm][place][i];
        check(t > 0, k->name);
        int j = i;
        while (j > 0 && t < ordered[j - 1])
        {
            ordered[j] = ordered[j - 1];
            j -= 1;
        }
        ordered[j] = t;
    }
    return 0.5 * (ordered[1] + ordered[2]);
}

int main(int argc, char** argv)
{
    char line[1024];
    const int arms = argc - 1;
    check(arms > 1 && arms <= MAX_ARMS, "number of arms");
    int n = 0;
    while (fgets(line, sizeof(line), stdin))
    {
        char label[32];
        int place;
        int r;
        double seconds;
        Kernel in = { 0 };
        check(sscanf(line, "%31s%d%d%63s%63s%d%lf%63s", label, &place, &r, in.name, in.group, &in.reps, &seconds, in.digest) == 8,
              line);
        int a = 0;
        const int p = place;
        int i = 0;
        while (a < arms && strcmp(label, argv[a + 1]) != 0)
        {
            a += 1;
        }
        while (i < n && strcmp(in.name, results[i].name) != 0)
        {
            i += 1;
        }
        check(a < arms && p >= 0 && p < LAYOUTS && i < KERNELS && r >= 0 && r < ROUNDS && seconds > 0 && in.reps > 0, line);
        if (i == n)
        {
            results[n++] = in;
        }
        Kernel* const k = &results[i];
        check(strcmp(in.group, k->group) == 0 && in.reps == k->reps && strcmp(in.digest, k->digest) == 0, line);
        check(k->seconds[a][p][r] == 0, line);
        k->seconds[a][p][r] = seconds;
    }
    check(!ferror(stdin) && n == KERNELS, "missing or extra kernel");
    puts("arm\tgroup\tkernel\tseconds\treps\tspeedup\tworst\tbest\twins\tdigest");
    for (int a = 0; a < arms; a += 1)
    {
        for (int i = 0; i < n; i += 1)
        {
            const Kernel* const k = &results[i];
            double wall = 0;
            double relative = 0;
            double worst = DBL_MAX;
            double best = 0;
            int wins = 0;
            for (int p = 0; p < LAYOUTS; p += 1)
            {
                const double t = midpoint(k, a, p);
                const double speedup = midpoint(k, 0, p) / t;
                relative += log(speedup);
                wall += log(t);
                worst = fmin(worst, speedup);
                best = fmax(best, speedup);
                wins += speedup > 1;
            }
            printf("%s\t%s\t%s\t%.9f\t%d\t%.6f\t%.6f\t%.6f\t%d\t%s\n", argv[a + 1], k->group, k->name,
                   exp(wall / LAYOUTS), k->reps, exp(relative / LAYOUTS), worst, best, wins, k->digest);
        }
    }
    return 0;
}
