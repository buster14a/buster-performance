// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use the original per-child and receipt checks for both acquisitions.
#include "screen.h"
#include <math.h>
#include <unistd.h>

static int first_arm;
static int slots[BUSTER_ARMS][BUSTER_REPEATS];
static int ids[BUSTER_REPEATS];
#include "receipts.h"

enum
{
    BUSTER_BLOCKS = 30,
    BUSTER_PRIVATE = 4,
    BUSTER_SHARED = 5,
};

static FILE* pairs;
static FILE* blocks;
static FILE* ranks;
static FILE* summary;

static FILE* table(const char* name, const char* header)
{
    FILE* file = fopen(name, "wx");
    check(file && fprintf(file, "%s\n", header) > 0, name);
    return file;
}

static void rank_row(const char* label, const Group* group, int row, int arm, const int* counts)
{
    int sorted[BUSTER_REPEATS];
    memcpy(sorted, counts, sizeof(sorted));
    qsort(sorted, BUSTER_REPEATS, sizeof(int), compare);
    int frequencies[3] = { 0 };
    int others = 0;
    for (int i = 0; i < BUSTER_REPEATS; i += 1)
    {
        int d = sorted[i] - sorted[0];
        if (d < 3)
        {
            frequencies[d] += 1;
        }
        else
        {
            others += 1;
        }
    }
    fprintf(ranks, "%s\t%05d.c\t%d\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.1f\n",
            label, group->inputs[row], group->pad, names[arm], total(counts),
            sorted[0], frequencies[0], frequencies[1], frequencies[2], others,
            sorted[13], sorted[14], sorted[27], median2(counts) / 2.);
}

typedef struct Stats Stats;
struct Stats
{
    int sum[2];
    int median_flags;
    int mean_flags;
    int both;
    int min_delta;
    int max_delta;
    double squares;
};

static void read_group(const char* label, const Group* group, int row, Stats* stats)
{
    Record r = { 0 };
    char path[BUSTER_PATH];
    log_name(path, 0, group);
    r.file = fopen(path, "r");
    check(r.file != NULL, path);
    copies(&r, 0, group);
    for (int k = 0; k < BUSTER_REPEATS; k += 1)
    {
        for (int pos = 0; pos < BUSTER_ARMS; pos += 1)
        {
            launch(&r, group->level, group, k, pos);
        }
    }
    read_line(&r);
    match(&r, "# end %d\n", (BUSTER_ARMS - first_arm) * BUSTER_REPEATS * group->count);
    check(fgetc(r.file) == EOF && !ferror(r.file) && !fclose(r.file), "trailing data");
    int id = group->inputs[row];
    const int* p = r.samples[row][BUSTER_PRIVATE];
    const int* s = r.samples[row][BUSTER_SHARED];
    int mp = median2(p);
    int ms = median2(s);
    int delta = total(s) - total(p);
    rank_row(label, group, row, BUSTER_PRIVATE, p);
    rank_row(label, group, row, BUSTER_SHARED, s);
    int low = 0;
    int high = 0;
    int before = 0;
    int count[BUSTER_COPIES] = { 0 };
    for (int k = 0; k < BUSTER_REPEATS; k += 1)
    {
        int pp = slots[BUSTER_PRIVATE][k];
        int ps = slots[BUSTER_SHARED][k];
        before += ps < pp;
        count[ids[k]] += 1;
        high += s[k] > p[k];
        low += s[k] < p[k];
        fprintf(pairs, "%s\t%05d.c\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
                label, id, group->pad, row + 1, group->count, k, ids[k], pp, ps, p[k], s[k], s[k] - p[k]);
    }
    check(before == 14, "pair order");
    for (int k = 0; k < BUSTER_COPIES; k += 1)
    {
        check(count[k] == 7, "copy weights");
    }
    fprintf(blocks, "%s\t%05d.c\t%d\t%.1f\t%.1f\t%.1f\t%d\t%d\t%d\t%.6f\t%d\t%d\t%d\t%d\t%d\n",
            label, id, group->pad, mp / 2., ms / 2., (ms - mp) / 2.,
            total(p), total(s), delta, delta / 28., low, 28 - low - high, high, ms > mp, flagged(delta));
    if (stats)
    {
        stats->sum[0] += total(p);
        stats->sum[1] += total(s);
        stats->median_flags += ms > mp;
        stats->mean_flags += flagged(delta);
        stats->both += ms > mp && flagged(delta);
        stats->squares += (double)delta * delta;
        if (delta < stats->min_delta) stats->min_delta = delta;
        if (delta > stats->max_delta) stats->max_delta = delta;
    }
    else
    {
        check(id == 68 ? mp == 112 && ms == 114 && delta == 7 :
                          mp == 56 && ms == 56 && delta == 16, "original comparisons");
    }
}

static void report(const Stats* stats, int id, int pad)
{
    double n = BUSTER_BLOCKS;
    int delta = stats->sum[1] - stats->sum[0];
    double mean = delta / n / BUSTER_REPEATS;
    double variance = (stats->squares - (double)delta * delta / n) / (n - 1);
    double half = 2.045229642 * sqrt(variance / n) / BUSTER_REPEATS;
    fprintf(summary, "%05d.c\t%d\t%d\t%d\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\t%d\t%d\t%d\t%d\t%d\n",
            id, pad, BUSTER_BLOCKS, BUSTER_BLOCKS * BUSTER_REPEATS, stats->sum[0], stats->sum[1], delta,
            mean, mean - half, mean + half, stats->min_delta, stats->max_delta,
            stats->median_flags, stats->mean_flags, stats->both);
}

int main(void)
{
    check(!flagged(14) && flagged(15) && !flagged(-15), "mean rule");
    pairs = table("pairs.tsv", "block\tfile\tpad\tindex\tlength\tsample\tcopy\tslot_p\tslot_s\tt6p\tt6s\tdelta");
    blocks = table("blocks.tsv", "block\tfile\tpad\tmed_p\tmed_s\td_med\tsum_p\tsum_s\td_sum\td_mean\tlower\tequal\thigher\tmedian_flag\tmean_flag");
    ranks = table("ranks.tsv", "block\tfile\tpad\tarm\tsum\tmin\tn_min\tn_min+1\tn_min+2\tn_other\tr14\tr15\tmax\tmedian");
    summary = table("summary.tsv", "file\tpad\tblocks\tpairs\tsum_p\tsum_s\td_sum\tmean_delta\tlo95\thi95\tmin_block_sum_delta\tmax_block_sum_delta\tmedian_flags\tmean_flags\tboth");
    Group batch[BUSTER_GROUPS] = { 0 };
    check(groups(block_id("0"), batch) == 16, "original group count");
    check(batch[0].inputs[3] == 68 && batch[0].count == 23 && batch[2].inputs[20] == 181 && batch[2].count == 29, "positions");
    Stats stats[2] = { { .min_delta = INT_MAX, .max_delta = INT_MIN }, { .min_delta = INT_MAX, .max_delta = INT_MIN } };
    for (int b = -1; b < BUSTER_BLOCKS; b += 1)
    {
        char label[16] = "original";
        if (b >= 0)
        {
            snprintf(label, sizeof(label), "B%03d", b);
        }
        check(!chdir(label), label);
        first_arm = b < 0 ? 0 : BUSTER_PRIVATE;
        read_group(label, &batch[0], 3, b < 0 ? NULL : &stats[0]);
        read_group(label, &batch[2], 20, b < 0 ? NULL : &stats[1]);
        check(!chdir(".."), "return");
    }
    check(used == 48 + 16 * BUSTER_BLOCKS, "all inodes");
    report(&stats[0], 68, 0);
    report(&stats[1], 181, 1056);
    check(!fclose(pairs) && !fclose(blocks) && !fclose(ranks) && !fclose(summary), "close");
    return 0;
}
