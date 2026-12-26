// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Add absolute times to the official wf_bench --sweep report. Read recorded samples only.
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    PADS = 8,
    ROUNDS = 25,
    ARMS = 4,
    COPIES = 4,
};

static const char* const projects[] = {
    "sqlite3",
    "shell",
    "lua33",
    "musl1336",
    "ctest220",
    "raddbg",
    "radbin",
    "lnk",
};

static void check(int ok, const char* what)
{
    if (!ok)
    {
        fprintf(stderr, "missing or invalid data in %s\n", what);
        exit(1);
    }
}

static int compare(const void* a, const void* b)
{
    const unsigned long x = *(const unsigned long*)a;
    const unsigned long y = *(const unsigned long*)b;
    return (x > y) - (x < y);
}

typedef struct Cell Cell;
struct Cell
{
    double main_ms;
    double head_ms;
    double ratio;
    double aa;
    int copies;
};

static Cell cell(const char* root, const char* corpus, int p)
{
    static const char* const labels[ARMS] = { "main", "head", "head-again", "main-again" };
    unsigned long wall[ARMS][COPIES][ROUNDS] = { 0 };
    char path[512];
    FILE* input = NULL;
    int copies = 0;
    for (int again = 1; input == NULL && again >= 0; again -= 1)
    {
        check((size_t)snprintf(path, sizeof(path), "%s/p%d-%s%s.raw", root, p, corpus, again ? "-again" : "") < sizeof(path), corpus);
        input = fopen(path, "r");
        check(input || (again && errno == ENOENT), path);
        copies = again ? 4 : 2;
    }
    char line[1024];
    int complete = 0;
    int rounds = 0;
    int observed = 0;
    int samples = 0;
    while (fgets(line, sizeof(line), input))
    {
        if (strncmp(line, "sample ", 7) == 0)
        {
            int r;
            int slot;
            int c;
            char label[32];
            char state[32];
            unsigned long ns;
            const int parsed = sscanf(line, "sample round=%d slot=%d label=%31s prev=%*s state=%31s wall_ns=%lu faults=%*d rss_kb=%*d copy=%d",
                                      &r, &slot, label, state, &ns, &c);
            const int a = (samples / 2) % ARMS;
            const int self = samples % 2;
            check(parsed == 6 && r == samples / (2 * ARMS * copies) + 1 && r <= ROUNDS && slot == samples % (2 * ARMS * copies) &&
                  c == slot / (2 * ARMS) && strcmp(labels[a], label) == 0 && strcmp(state, self ? "self" : "other") == 0 && ns > 0, path);
            if (self)
            {
                wall[a][c][r - 1] = ns;
            }
            samples += 1;
        }
        complete = sscanf(line, "complete sweep=%*s cell=%*s copies=%d rounds=%d", &observed, &rounds) == 2;
    }
    check(!ferror(input) && complete && observed == copies && rounds >= 13 && rounds <= ROUNDS &&
          rounds % 2 == 1 && (copies == 2 || rounds == ROUNDS) && samples == 2 * rounds * ARMS * copies, path);
    fclose(input);
    double sums[ARMS] = { 0 };
    for (int a = 0; a < ARMS; a += 1)
    {
        for (int c = 0; c < copies; c += 1)
        {
            qsort(wall[a][c], (size_t)rounds, sizeof(unsigned long), compare);
            sums[a] += wall[a][c][rounds / 2];
        }
    }
    const double scale = 1e-6 / (2 * copies);
    const double main_ms = (sums[0] + sums[3]) * scale;
    const double head_ms = (sums[1] + sums[2]) * scale;
    return (Cell){ main_ms, head_ms, head_ms / main_ms, sums[3] / sums[0], copies };
}

int main(int argc, char** argv)
{
    check(argc == 2, "usage: cold sweep/raw > cold.tsv 2> pads.tsv");
    puts("corpus\tmain_ms\thead_ms\tmean_H_over_M\tspeedup\tworst_pad_ratio\tcontrol");
    fprintf(stderr, "corpus\tpad\tmain_ms\thead_ms\tH_over_M\tcontrol\tcopies_per_label\n");
    double total = 0;
    const int count = (int)(sizeof(projects) / sizeof(*projects));
    for (int i = 0; i < count; i += 1)
    {
        double base = 0;
        double head = 0;
        double mean = 0;
        double worst = 0;
        double control = 0;
        for (int p = 0; p < PADS; p += 1)
        {
            const Cell s = cell(argv[1], projects[i], p * 528);
            fprintf(stderr, "%s\t%d\t%.9f\t%.9f\t%.8f\t%.8f\t%d\n", projects[i], p * 528, s.main_ms, s.head_ms, s.ratio, s.aa, s.copies);
            base += s.main_ms;
            head += s.head_ms;
            mean += s.ratio;
            control += s.aa;
            worst = fmax(worst, s.ratio);
        }
        const double speedup = PADS / mean;
        total += log(speedup);
        printf("%s\t%.6f\t%.6f\t%.8f\t%.8f\t%.8f\t%.8f\n", projects[i], base / PADS, head / PADS, mean / PADS, speedup, worst, control / PADS);
    }
    printf("geomean\t-\t-\t%.8f\t%.8f\t-\t-\n", exp(-total / count), exp(total / count));
    return 0;
}
