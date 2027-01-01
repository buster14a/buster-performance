// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use the original reader's independent rotation table and decision functions.
// reader.patch accepts equal images, tracks inodes across blocks and reads the
// single-slot diagnostic. No qualification command calls this offline program.
#define main original_decide
#include "read.inc"
#undef main
#include <math.h>

enum
{
    BUSTER_SCREENS = 100,
    BUSTER_PAIRS = 30,
    BUSTER_CASES = 5,
    BUSTER_DIRECT = 3,
};

typedef struct Tally Tally;
struct Tally
{
    int veto;
    int guard;
    int either;
    int positive;
    int losses[BUSTER_CANDIDATE];
};

static Tally cases[BUSTER_CASES];
static FILE* blocks;
static FILE* cells;
static FILE* ranks;
static FILE* pairs;
static FILE* effects;
static FILE* rates;
static int child_count;

static FILE* open_file(const char* path, const char* mode)
{
    FILE* file = fopen(path, mode);
    check(file != NULL, path);
    return file;
}

static void close_record(Record* r, int count)
{
    read_line(r);
    match(r, "# end %d\n", count);
    check(fgetc(r->file) == EOF && !ferror(r->file) && !fclose(r->file), "trailing data");
    child_count += count;
}

static int middle(char series, int id, const Group* group, const char* slot, const int* data)
{
    int sorted[BUSTER_REPEATS];
    memcpy(sorted, data, sizeof(sorted));
    qsort(sorted, BUSTER_REPEATS, sizeof(int), compare);
    int m = median2(data);
    fprintf(ranks, "%c%03d\t%d\t%d\t%s\t%d\t%d\t%d\t%d\t%.1f", series, id, group->level,
            group->pad, slot, sorted[0], sorted[13], sorted[14], sorted[27], m / 2.);
    for (int k = 0; k < BUSTER_COPIES; k += 1)
    {
        int copy[7];
        for (int cycle = 0; cycle < 7; cycle += 1)
        {
            copy[cycle] = data[4 * cycle + (k + 8 - cycle) % 4];
        }
        qsort(copy, 7, sizeof(int), compare);
        fprintf(ranks, "\t%d", copy[3]);
    }
    fputc('\n', ranks);
    return m;
}

static void interval(const char* name, int events)
{
    const double n = BUSTER_SCREENS;
    const double z = 1.959963984540054;
    double p = events / n;
    double center = (events + z * z / 2) / (n + z * z);
    double half = z * sqrt(events * (1 - p) + z * z / 4) / (n + z * z);
    double lo = events ? center - half : 0;
    double hi = events == BUSTER_SCREENS ? 1 : center + half;
    fprintf(rates, "%s\t%d\t%d\t%.6f\t%.6f\t%.6f\n", name, events, BUSTER_SCREENS, p, lo, hi);
}

#include "diagnostics.h"

static void read_case(int id, int index, const Group* g, Tally* block)
{
    char path[BUSTER_PATH];
    int n = snprintf(path, sizeof(path), "records/A%03d/00-%s.log", id, g->list);
    format_path(path, sizeof(path), n);
    Record r = { .file = open_file(path, "r"), .arms = BUSTER_ARMS };
    copies(&r, 0, g);
    for (int i = 0; i < BUSTER_REPEATS; i += 1)
    {
        for (int pos = 0; pos < r.arms; pos += 1)
        {
            launch(&r, g->level, g, i, pos);
        }
    }
    close_record(&r, BUSTER_ARMS * BUSTER_REPEATS);
    fprintf(cells, "A%03d\t%d\t%d\t%05d.c", id, g->level, g->pad, g->inputs[0]);
    int m[BUSTER_ARMS];
    for (int a = 0; a < BUSTER_ARMS; a += 1)
    {
        m[a] = middle('A', id, g, names[a], r.samples[0][a]);
        fprintf(cells, "\t%.1f", m[a] / 2.);
    }
    int higher = 0;
    int candidate = m[BUSTER_CANDIDATE];
    Tally* t = &cases[index];
    for (int i = 0; i < BUSTER_CANDIDATE; i += 1)
    {
        int d = candidate - m[i];
        fprintf(cells, "\t%.1f", d / 2.);
        t->losses[i] += d > 0;
        higher += d > 0;
    }
    observe(id, index, &r, m);
    bool veto = increased(m);
    bool guard = g->level == 2 && (candidate > 276 || candidate >= m[0] || candidate >= m[2]);
    bool stop = rejected(m, g->level == 2);
    check(veto == (higher > 0) && stop == (veto || guard), "veto or guard");
    fprintf(cells, "\t%.1f\t%d\t%d\t%d\t%d\n", (candidate - m[6]) / 2., higher, veto, guard, stop);
    t->positive += higher;
    t->veto += veto;
    t->guard += guard;
    t->either += stop;
    block->positive += higher;
    block->veto += veto;
    block->guard += guard;
    block->either += stop;
}

static void screens(const Group* batch)
{
    Tally total = { 0 };
    fprintf(cells, "block\tlevel\tpad\tinput\tt4p\tt4s\tt5p\tt5s\tt6p\tt7s\tt6s"
            "\td_t4p\td_t4s\td_t5p\td_t5s\td_t6p\td_reference\tpositive\tveto\tguard_miss\tstop\n");
    fprintf(blocks, "block\tpositive_of_25\tvetoed_cases\tguard_misses\tany_veto\tany_guard_miss\tfull_stop\n");
    for (int id = 0; id < BUSTER_SCREENS; id += 1)
    {
        Tally b = { 0 };
        for (int i = 0; i < BUSTER_CASES; i += 1)
        {
            read_case(id, i, &batch[i], &b);
        }
        fprintf(blocks, "A%03d\t%d\t%d\t%d\t%d\t%d\t%d\n", id, b.positive, b.veto, b.guard,
                b.veto > 0, b.guard > 0, b.either > 0);
        veto_by_id[id] = b.veto > 0;
        total.veto += b.veto > 0;
        total.guard += b.guard > 0;
        total.either += b.either > 0;
    }
    fprintf(rates, "event\tblocks\ttotal\trate\twilson_low\twilson_high\n");
    interval("any_higher", total.veto);
    interval("any_guard_miss", total.guard);
    interval("full_stop", total.either);
    FILE* out = open_file("cases.tsv", "w");
    fprintf(out, "level\tpad\tinput\tvs_t4p\tvs_t4s\tvs_t5p\tvs_t5s\tvs_t6p\tpositive_of_500\tvetoed_blocks\tguard_misses\tstops\n");
    for (int i = 0; i < BUSTER_CASES; i += 1)
    {
        const Tally* t = &cases[i];
        fprintf(out, "%d\t%d\t%05d.c", batch[i].level, batch[i].pad, batch[i].inputs[0]);
        for (int j = 0; j < BUSTER_CANDIDATE; j += 1)
        {
            fprintf(out, "\t%d", t->losses[j]);
        }
        fprintf(out, "\t%d\t%d\t%d\t%d\n", t->positive, t->veto, t->guard, t->either);
    }
    check(!ferror(out) && !fclose(out), "case totals");
}

static void position(int id, int index, const Group* direct, int length, int at, int* m)
{
    static const char* const labels[] = { "S", "F", "L" };
    static const char* const orders[] = { "012", "021", "102", "120", "201", "210" };
    int data[3][BUSTER_REPEATS] = { 0 };
    char path[BUSTER_PATH];
    int n = snprintf(path, sizeof(path), "records/P%03d/position-%d.log", id, direct->pad);
    format_path(path, sizeof(path), n);
    Record r = { .file = open_file(path, "r"), .arms = 1 };
    copies(&r, id, direct);
    Group g = *direct;
    for (int i = 0; i < BUSTER_REPEATS; i += 1)
    {
        const char* order = orders[(i + id) % 6];
        for (int j = 0; j < 3; j += 1)
        {
            int k = order[j] - '0';
            g.count = k ? length : 1;
            g.list[0] = "sFL"[k];
            digest("lists.sha256", g.list, r.list_hash);
            read_line(&r);
            match(&r, "# list %s %d %s\n", g.list, g.count, r.list_hash);
            launch(&r, 0, &g, i, 0);
            data[k][i] = r.samples[k == 2 ? at - 1 : 0][0][i];
            position_counts[index][k][data[k][i]] += 1;
        }
    }
    close_record(&r, BUSTER_REPEATS * (1 + 2 * length));
    fprintf(pairs, "P%03d\t%d\t%d\t%d", id, g.pad, length, at);
    for (int k = 0; k < 3; k += 1)
    {
        m[k] = middle('P', id, direct, labels[k], data[k]);
        fprintf(pairs, "\t%.1f", m[k] / 2.);
    }
    fprintf(pairs, "\t%.1f\t%.1f\t%.1f\n", (m[1] - m[2]) / 2., (m[0] - m[1]) / 2., (m[0] - m[2]) / 2.);
}

// Exact two-sided sign test conditional on the number of non-tied blocks.
// With at most 30 trials, binomial coefficients and their sums fit exactly.
static double sign_test(int below, int above)
{
    int n = below + above;
    int end = below < above ? below : above;
    double term = 1;
    double tail = 1;
    for (int i = 1; i <= end; i += 1)
    {
        term = term * (n - i + 1) / i;
        tail += term;
    }
    return fmin(1, ldexp(2 * tail, -n));
}

static void positions(const Group* batch)
{
    static const int lengths[] = { 23, 25, 28 };
    static const int at[] = { 17, 17, 20 };
    int med[BUSTER_DIRECT][BUSTER_PAIRS][3];
    fprintf(pairs, "block\tpad\tlength\tlater_index\tS\tF\tL\tF-L\tS-F\tS-L\n");
    for (int id = 0; id < BUSTER_PAIRS; id += 1)
    {
        for (int i = 0; i < BUSTER_DIRECT; i += 1)
        {
            position(id, i, &batch[i], lengths[i], at[i], med[i][id]);
        }
    }
    // Each starting permutation occurs in five blocks per pad.
    FILE* strata = open_file("strata.tsv", "w");
    fprintf(strata, "pad\tblock_mod_6\tnegative\ttied\tpositive\tmedian_F-L\n");
    for (int i = 0; i < BUSTER_DIRECT; i += 1)
    {
        for (int start = 0; start < 6; start += 1)
        {
            int d[5];
            int below = 0;
            int above = 0;
            for (int j = 0; j < 5; j += 1)
            {
                const int* m = med[i][6 * j + start];
                d[j] = m[1] - m[2];
                below += d[j] < 0;
                above += d[j] > 0;
            }
            qsort(d, 5, sizeof(int), compare);
            fprintf(strata, "%d\t%d\t%d\t%d\t%d\t%.1f\n", batch[i].pad, start, below, 5 - above - below, above, d[2] / 2.);
        }
    }
    check(!ferror(strata) && !fclose(strata), "order strata");
    fprintf(effects, "pad\tcontrast\tmin\tmedian\tmax\tnegative\ttied\tpositive\texact_p_primary\n");
    for (int i = 0; i < BUSTER_DIRECT; i += 1)
    {
        for (int contrast = 0; contrast < 3; contrast += 1)
        {
            int below = 0;
            int above = 0;
            int d[BUSTER_PAIRS];
            for (int j = 0; j < BUSTER_PAIRS; j += 1)
            {
                const int* m = med[i][j];
                d[j] = m[contrast == 0 ? 1 : 0] - m[contrast == 1 ? 1 : 2];
                below += d[j] < 0;
                above += d[j] > 0;
            }
            qsort(d, BUSTER_PAIRS, sizeof(int), compare);
            static const char* const label[] = { "F-L", "S-F", "S-L" };
            fprintf(effects, "%d\t%s\t%.1f\t%.2f\t%.1f\t%d\t%d\t%d\t", batch[i].pad, label[contrast],
                    d[0] / 2., (d[14] + d[15]) / 4., d[29] / 2., below, BUSTER_PAIRS - below - above, above);
            if (contrast == 0)
            {
                fprintf(effects, "%.12g\n", sign_test(below, above));
            }
            else
            {
                fputs("-\n", effects);
            }
        }
    }
}

int main(void)
{
    test_boundary();
    check(sign_test(0, 0) == 1 && sign_test(1, 3) == 0.625 && sign_test(30, 0) == 0x1p-29, "sign test");
    Group batch[BUSTER_GROUPS] = { 0 };
    check(groups(0, batch) == BUSTER_CASES, "five-case panel");
    blocks = open_file("blocks.tsv", "w");
    cells = open_file("cells.tsv", "w");
    ranks = open_file("ranks.tsv", "w");
    pairs = open_file("pairs.tsv", "w");
    effects = open_file("effects.tsv", "w");
    rates = open_file("rates.tsv", "w");
    fprintf(ranks, "block\tlevel\tpad\tslot\tmin\trank14\trank15\tmax\tmedian\tcopy0\tcopy1\tcopy2\tcopy3\n");
    screens(batch);
    positions(batch);
    diagnostics(batch);
    check(used == 14360 && child_count == 228200, "copy or child count");
    FILE* outputs[] = { blocks, cells, ranks, pairs, effects, rates };
    for (int i = 0; i < 6; i += 1)
    {
        check(!ferror(outputs[i]) && !fclose(outputs[i]), "table write");
    }
    printf("Verified %d distinct tmpfs copies and %d children.\n", used, child_count);
    return 0;
}
