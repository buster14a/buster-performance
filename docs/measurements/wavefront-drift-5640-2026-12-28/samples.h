// Strictly replay two on-disk wf_bench formats. The two-arm 2026-12-22 files
// have fixed lengths but no sweep receipts. The four-arm files have both
// predecessor states, a manifest-bound receipt and possibly an early stop.
#pragma once
#include "common.h"

typedef struct Cell Cell;
struct Cell
{
    int rounds;
    double self[4][4];
    double other[4][4];
    double ratio;
    double spread;
    double base13;
};

static int compare_time(const void* a, const void* b)
{
    double x = *(const double*)a;
    double y = *(const double*)b;
    return (x > y) - (x < y);
}

static void read_sample(FILE* f, int round, int slot, const char** labels, int arms, int copies, double* value)
{
    char buf[512];
    char kind[16];
    char label[32];
    char state[16];
    char prev[32];
    int r, s, copy, last, end = -1;
    unsigned long long ns;
    BUSTER_CHECK(line(f, buf));
    int unit = round < 0 ? slot : slot / 2;
    if (round < 0)
    {
        BUSTER_CHECK(sscanf(buf, "first label=%31s wall_ns=%15llu faults=%*9u copy=%1d%n", label, &ns, &copy, &end) == 3);
    }
    else
    {
        int prior = (unit + arms * copies - (slot % 2 == 0)) % (arms * copies);
        int fields = sscanf(buf, "%15s round=%3d slot=%2d label=%31s prev=%31s state=%15s wall_ns=%15llu faults=%*9u rss_kb=%*9u copy=%1d prev_copy=%1d%n",
                            kind, &r, &s, label, prev, state, &ns, &copy, &last, &end);
        BUSTER_CHECK(fields == 9 && r == round && s == slot);
        BUSTER_CHECK(strcmp(kind, round ? "sample" : "warmup") == 0);
        BUSTER_CHECK(strcmp(state, slot % 2 ? "self" : "other") == 0);
        BUSTER_CHECK(strcmp(prev, labels[prior % arms]) == 0 && last == prior / arms);
    }
    BUSTER_CHECK(end >= 0 && buf[end] == 0 && ns > 0 && ns < 1000000000000ULL);
    BUSTER_CHECK(copy == unit / arms && strcmp(label, labels[unit % arms]) == 0);
    *value = (double)ns;
}

static Cell read_cell(const char* path, const char* receipt, int copies, int expected, const char* first)
{
    const char* labels[] = { first, "head", "head-again", "main-again" };
    int arms = receipt ? 4 : 2;
    int units = arms * copies;
    int limit = receipt ? 25 : expected;
    double times[32][31];
    Cell cell = { 0 };
    FILE* f = source(path);
    char buf[512];
    BUSTER_CHECK(copies >= 1 && copies <= 4 && limit >= 1 && limit <= 31 && limit % 2 == 1);
    for (int i = 0; i < units; i += 1)
    {
        double ignored;
        read_sample(f, -1, i, labels, arms, copies, &ignored);
    }
    for (int r = 0; r <= limit; r += 1)
    {
        int lead = fgetc(f);
        BUSTER_CHECK(lead != EOF && ungetc(lead, f) != EOF);
        if (receipt && lead == receipt[0])
        {
            break;
        }
        for (int s = 0; s < 2 * units; s += 1)
        {
            // Round zero is overwritten by the first kept observation.
            read_sample(f, r, s, labels, arms, copies, &times[s][r ? r - 1 : 0]);
        }
        cell.rounds = r;
    }
    int n = cell.rounds;
    if (receipt)
    {
        char last[256];
        int size = snprintf(last, sizeof(last), "%s copies=%d rounds=%d", receipt, copies, n);
        BUSTER_CHECK(size > 0 && (size_t)size < sizeof(last));
        BUSTER_CHECK(line(f, buf) && strcmp(buf, last) == 0);
        BUSTER_CHECK(n == 25 || (copies == 2 && n >= 13 && n % 2 == 1));
    }
    BUSTER_CHECK(!line(f, buf) && (receipt || n == expected));
    fclose(f);

    double sums[2] = { 0 };
    double lo[2] = { 0 };
    double hi[2] = { 0 };
    double fast = INFINITY;
    double slow = 0;
    for (int i = 0; i < units; i += 1)
    {
        int a = i % arms;
        int c = i / arms;
        int head = a == 1 || a == 2;
        double* self = times[2 * i + 1];
        double* other = times[2 * i];
        if (receipt && !head)
        {
            double prefix[13];
            memcpy(prefix, self, sizeof(prefix));
            qsort(prefix, 13, sizeof(double), compare_time);
            cell.base13 += prefix[6] / (2 * copies);
        }
        qsort(self, n, sizeof(double), compare_time);
        qsort(other, n, sizeof(double), compare_time);
        cell.self[a][c] = self[n / 2];
        cell.other[a][c] = other[n / 2];
        sums[head] += self[n / 2];
        if (!head)
        {
            slow = fmax(slow, self[n / 2]);
            fast = fmin(fast, self[n / 2]);
        }
        if (receipt)
        {
            lo[head] += self[n - 13];
            hi[head] += self[12];
        }
    }
    cell.spread = slow / fast - 1;
    cell.ratio = sums[1] / sums[0];
    if (receipt && n < 25)
    {
        // The 13th order statistic must stay within the recorded stop bounds
        // even if every missing time sorts before (or after) every kept time.
        double upper = hi[1] / lo[0];
        double lower = lo[1] / hi[0];
        BUSTER_CHECK(upper < 1.0075 && upper - cell.ratio <= 0.005 && cell.ratio - lower <= 0.005);
    }
    return cell;
}
