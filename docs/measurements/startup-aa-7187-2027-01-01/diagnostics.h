// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Descriptive checks requested in review. None feeds back into the decision.
typedef struct Moments Moments;
struct Moments
{
    double sum;
    double squares;
    int count;
};

typedef struct Panel Panel;
struct Panel
{
    Moments all;
    Moments block[100];
    Moments physical[100][4][7];
    Moments by_copy[100][4];
    Moments round[100][28];
    Moments slot[7];
    int histogram[3][7][10000];
};

static Panel panels[5];
static int position_counts[3][3][10000];
static bool event[100][8];
static int veto_by_id[100];
static int deltas[5][40001];

static void add(Moments* m, double x)
{
    m->sum += x;
    m->squares += x * x;
    m->count += 1;
}

static double centered(const Moments* m, double mean)
{
    double delta = m->sum / m->count - mean;
    return m->count * delta * delta;
}

static void observe(int id, int index, const Record* r, const int* m)
{
    Panel* p = &panels[index];
    for (int i = 0; i < 28; i += 1)
    {
        int cycle = i / 4;
        int k = (cycle + i % 4) % 4;
        for (int j = 0; j < 7; j += 1)
        {
            int offset = "0162534"[k % 2 ? 6 - j : j] - '0';
            int arm = (offset + cycle + k) % 7;
            int x = r->samples[0][arm][i];
            add(&p->all, x);
            add(&p->block[id], x);
            add(&p->physical[id][k][arm], x);
            add(&p->by_copy[id][k], x);
            add(&p->round[id][i], x);
            add(&p->slot[j], x);
            p->histogram[0][arm][x] += 1;
            p->histogram[1][j][x] += 1;
            p->histogram[2][k][x] += 1;
        }
    }
    for (int a = 0; a < 5; a += 1)
    {
        deltas[index][20000 + m[5] - m[a]] += 1;
        if (m[5] > m[a])
        {
            event[id][index < 3 ? 0 : 1] = true;
            event[id][2] |= index == 0 || (index < 3 && a < 4);
        }
    }
    if (index >= 3)
    {
        int lower = m[0] < m[2] ? m[0] : m[2];
        event[id][3] |= m[5] > 276;
        event[id][4] |= m[5] >= lower;
        event[id][5] |= m[5] > lower;
        event[id][6] |= m[5] >= lower + 2;
    }
    event[id][7] |= index == 0 && m[5] > m[6];
}

static void distribution(FILE* out, const Group* g, const char* factor, int key, const int* bins, int expected)
{
    Moments m = { 0 };
    for (int i = 0; i < 10000; i += 1)
    {
        m.count += bins[i];
        m.sum += i * bins[i];
    }
    check(m.count == expected, "factor coverage");
    for (int i = 0; i < 10000; i += 1)
    {
        if (bins[i])
        {
            fprintf(out, "%d\t%d\t%s\t%d\t%d\t%.6f\t%d\t%d\n", g->level, g->pad, factor, key,
                    expected, m.sum / expected, i, bins[i]);
        }
    }
}

// Balanced rounds cross seven physical files at each (block, copy).
// Remove each parent sum of squares before reporting its nested children.
static void spread(FILE* out, const Group* g, const Panel* p)
{
    double mean = p->all.sum / p->all.count;
    double total = p->all.squares - p->all.sum * mean;
    double block = 0;
    double copy = 0;
    double file = 0;
    double round = 0;
    double slot = 0;
    for (int b = 0; b < 100; b += 1)
    {
        block += centered(&p->block[b], mean);
        for (int k = 0; k < 4; k += 1)
        {
            copy += centered(&p->by_copy[b][k], mean);
            for (int a = 0; a < 7; a += 1)
            {
                file += centered(&p->physical[b][k][a], mean);
            }
        }
        for (int i = 0; i < 28; i += 1)
        {
            round += centered(&p->round[b][i], mean);
        }
    }
    for (int j = 0; j < 7; j += 1)
    {
        slot += centered(&p->slot[j], mean);
    }
    double residual = total - file - round + copy - slot;
    check(residual >= -1e-6, "sum of squares");
    fprintf(out, "%d\t%d\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\n", g->level, g->pad,
            total, block, copy - block, file - copy, round - copy, slot, residual);
}

static void diagnostics(const Group* batch)
{
    FILE* hist = open_file("distributions.tsv", "w");
    FILE* variation = open_file("variation.tsv", "w");
    FILE* size = open_file("differences.tsv", "w");
    fprintf(hist, "level\tpad\tfactor\tindex\tlaunches\tmean\tminor\tfrequency\n");
    fprintf(variation, "level\tpad\ttotal_ss\tblock\tcopy_group\tfile\tround\torder_slot\tresidual\n");
    fprintf(size, "level\tpad\tcandidate_minus_control\tcomparisons\n");
    for (int i = 0; i < 5; i += 1)
    {
        const Group* g = &batch[i];
        const Panel* p = &panels[i];
        spread(variation, g, p);
        for (int j = 0; j < 7; j += 1)
        {
            distribution(hist, g, "role", j, p->histogram[0][j], 2800);
            distribution(hist, g, "slot", j, p->histogram[1][j], 2800);
            if (j < 4)
            {
                distribution(hist, g, "copy", j, p->histogram[2][j], 4900);
            }
            if (i < 3 && j < 3)
            {
                distribution(hist, g, "list", j, position_counts[i][j], 840);
            }
        }
        for (int j = 0; j <= 40000; j += 1)
        {
            if (deltas[i][j])
            {
                fprintf(size, "%d\t%d\t%.1f\t%d\n", g->level, g->pad, (j - 20000) / 2., deltas[i][j]);
            }
        }
        interval(g->list, cases[i].veto);
    }
    check(!ferror(hist) && !fclose(hist) && !ferror(variation) && !fclose(variation) &&
          !ferror(size) && !fclose(size), "diagnostic tables");
    static const char* const labels[] = {
        "direct", "optimized", "direct_13", "ceiling", "strict", "above_lower_private", "one_fault_sensitivity", "pad0_above_reference",
    };
    for (int j = 0; j < 8; j += 1)
    {
        int count = 0;
        for (int b = 0; b < 100; b += 1)
        {
            count += event[b][j];
        }
        interval(labels[j], count);
    }
    FILE* drift = open_file("chronology.tsv", "w");
    fprintf(drift, "first\tlast\tvetoed\tblocks\n");
    for (int width = 10; width <= 50; width *= 5)
    {
        for (int start = 0; start < 100; start += width)
        {
            int count = 0;
            for (int i = start; i < start + width; i += 1)
            {
                count += veto_by_id[i];
            }
            fprintf(drift, "A%03d\tA%03d\t%d\t%d\n", start, start + width - 1, count, width);
        }
    }
    check(!ferror(drift) && !fclose(drift), "chronology");
    double mean = 0;
    double lag = 0;
    double ss = 0;
    int runs = 1;
    for (int i = 0; i < 100; i += 1)
    {
        mean += veto_by_id[i];
    }
    mean /= 100;
    for (int i = 0; i < 100; i += 1)
    {
        double x = veto_by_id[i] - mean;
        ss += x * x;
        if (i)
        {
            runs += veto_by_id[i] != veto_by_id[i - 1];
            lag += x * (veto_by_id[i - 1] - mean);
        }
    }
    printf("Veto sequence runs %d, lag-one autocorrelation %.5f.\n", runs, ss ? lag / ss : NAN);
}
