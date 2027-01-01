// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Offline only. The original slot reader, rotation table, ties and guard
// come from startup-00162 with startup-aa's identity and list checks.
#define main archived_decide
#include "read.inc"
#undef main
#include <math.h>

enum
{
    BUSTER_TEST = 200,
    BUSTER_CASES = 5,
    BUSTER_PAIRS = 30,
    BUSTER_DIRECT = 3,
    BUSTER_RANK = 0,
    BUSTER_MEAN = 1,
    BUSTER_RULES = 2,
};

static const char* const methods[] = { "median", "mean" };
static FILE* rates;
static FILE* ranks;
static FILE* cells;
static FILE* blocks;
static FILE* sequence;

static FILE* output(const char* path, const char* labels)
{
    FILE* f = fopen(path, "wx");
    check(f && fputs(labels, f) >= 0, path);
    return f;
}

static void finish_file(FILE* f)
{
    check(!ferror(f) && !fclose(f), "write table");
}

static void interval(FILE* f, int x, int n)
{
    check(x >= 0 && x <= n && n > 0, "denominator");
    const double z = 1.959963984540054;
    double p = (double)x / n;
    double c = (x + z * z / 2) / (n + z * z);
    double h = z * sqrt(x * (1 - p) + z * z / 4) / (n + z * z);
    fprintf(f, "\t%d\t%d\t%.6f\t%.6f\t%.6f\n", x, n, p, x ? c - h : 0, x < n ? c + h : 1);
}

static int total(const int* counts)
{
    int sum = 0;
    for (int i = 0; i < BUSTER_REPEATS; i += 1)
    {
        sum += counts[i];
    }
    return sum;
}

static bool flagged(int delta)
{
    return delta > BUSTER_REPEATS / 2;
}

static void close_record(Record* r, int count)
{
    read_line(r);
    match(r, "# end %d\n", count);
    check(fgetc(r->file) == EOF && !ferror(r->file) && !fclose(r->file), "end of stream");
}

static int report_rank(char series, int id, const Group* g, const char* slot, const int* counts)
{
    int sorted[BUSTER_REPEATS];
    memcpy(sorted, counts, sizeof(sorted));
    qsort(sorted, BUSTER_REPEATS, sizeof(int), compare);
    int m = median2(counts);
    fprintf(ranks, "%c%03d\t%d\t%d\t%s\t%d\t%d\t%d\t%d\t%d\t%.1f\n",
            series, id, g->level, g->pad, slot, total(counts), sorted[0], sorted[13], sorted[14], sorted[27], m / 2.);
    return m;
}

// Keep blocks intact, including overlapping controls and both optimized pads.
// votes[rule][case][added faults] counts the controls that would veto.
typedef struct Screen Screen;
struct Screen
{
    int votes[BUSTER_RULES][BUSTER_CASES][3];
    int veto[BUSTER_RULES];
    int invalid;
    int strict;
    int ceiling;
};

static FILE* exceptions;
static Screen screens[BUSTER_TEST];

static void read_case(int id, int index, const Group* g, Screen* s)
{
    char path[BUSTER_PATH];
    int n = snprintf(path, sizeof(path), "records/A%03d/00-%s.log", id, g->list);
    format_path(path, sizeof(path), n);
    Record r = { .file = fopen(path, "r"), .arms = BUSTER_ARMS };
    check(r.file != NULL, path);
    copies(&r, 0, g);
    for (int sample = 0; sample < BUSTER_REPEATS; sample += 1)
    {
        for (int pos = 0; pos < r.arms; pos += 1)
        {
            launch(&r, g->level, g, sample, pos);
            if (r.self_major)
            {
                check(exceptions != NULL, "archive launcher major");
                fprintf(exceptions, "A%03d\t%d\t%d\t%d\t%d\t%d\n", id, g->level, g->pad, sample, pos, r.self_major);
                check(r.self_major == 1 && !s->invalid, "unexpected repeated launcher fault");
                s->invalid = 1;
            }
        }
    }
    close_record(&r, r.arms * BUSTER_REPEATS);
    int med[BUSTER_ARMS];
    int sum[BUSTER_ARMS];
    for (int a = 0; a < r.arms; a += 1)
    {
        med[a] = report_rank('A', id, g, names[a], r.samples[0][a]);
        sum[a] = total(r.samples[0][a]);
    }
    for (int a = 0; a < BUSTER_CANDIDATE; a += 1)
    {
        int dm = med[BUSTER_CANDIDATE] - med[a];
        int ds = sum[BUSTER_CANDIDATE] - sum[a];
        fprintf(cells, "A%03d\t%d\t%d\t%s\t%.1f\t%d\t%.6f\t%d\t%d\n",
                id, g->level, g->pad, names[a], dm / 2., ds, ds / 28., dm > 0, flagged(ds));
        for (int shift = 0; shift <= (g->level ? 2 : 1); shift += 1)
        {
            s->votes[BUSTER_RANK][index][shift] += dm + 2 * shift > 0;
            s->votes[BUSTER_MEAN][index][shift] += flagged(ds + BUSTER_REPEATS * shift);
        }
    }
    int x = med[BUSTER_CANDIDATE];
    bool strict = g->level && (x >= med[0] || x >= med[2]);
    bool ceiling = g->level && x > 276;
    bool higher = s->votes[BUSTER_RANK][index][0] != 0;
    check(higher == increased(med) && rejected(med, g->level != 0) == (higher || strict || ceiling), "guard");
    s->strict |= strict;
    s->ceiling |= ceiling;
    for (int rule = 0; rule < BUSTER_RULES; rule += 1)
    {
        s->veto[rule] |= s->votes[rule][index][0] > 0;
    }
}

static void risk(const char* sample, const char* event, const char* method, int n, int x)
{
    fprintf(rates, "%s\t%s\t%s", sample, event, method);
    interval(rates, x, n);
}

static void summarize_screens(const char* label, int start, int end, bool clean)
{
    int joint[2][2] = { 0 };
    int full[2] = { 0 };
    int strict = 0;
    int ceiling = 0;
    int n = end - start;
    for (int i = start; i < end; i += 1)
    {
        const Screen* s = &screens[i];
        if (clean && s->invalid)
        {
            n -= 1;
            continue;
        }
        joint[s->veto[0]][s->veto[1]] += 1;
        strict += s->strict;
        ceiling += s->ceiling;
        for (int j = 0; j < BUSTER_RULES; j += 1)
        {
            full[j] += s->veto[j] || s->strict || s->ceiling;
        }
    }
    fprintf(sequence, "%s\tA%03d\tA%03d\t%d\t%d\t%d\t%d\n", label, start, end - 1,
            joint[0][0], joint[1][0], joint[0][1], joint[1][1]);
    if (n >= 50)
    {
        risk(label, "false_veto", "median", n, joint[1][0] + joint[1][1]);
        risk(label, "false_veto", "mean", n, joint[0][1] + joint[1][1]);
        risk(label, "miss_strict_win", "guard", n, strict);
        risk(label, "above_138", "guard", n, ceiling);
        risk(label, "combined_stop", "median", n, full[0]);
        risk(label, "combined_stop", "mean", n, full[1]);
        if (clean)
        {
            int m = end - start;
            int missing = m - n;
            for (int j = 0; j < BUSTER_RULES; j += 1)
            {
                int x = joint[1][1] + (j ? joint[0][1] : joint[1][0]);
                risk("exceptions_never_veto", "false_veto", methods[j], m, x);
                risk("exceptions_always_veto", "false_veto", methods[j], m, x + missing);
            }
        }
    }
}

static void sensitivity(const Group* batch, int count, int excluded)
{
    FILE* f = output(excluded ? "clean-case-risk.tsv" : "case-risk.tsv", "level\tpad\tshift\tmethod\tevent\tx\tn\trate\tlow\thigh\n");
    for (int i = 0; i < BUSTER_CASES; i += 1)
    {
        const Group* g = &batch[i];
        for (int shift = 0; shift <= (g->level ? 2 : 1); shift += 1)
        {
            for (int j = 0; j < BUSTER_RULES; j += 1)
            {
                int none = 0;
                int partial = 0;
                for (int b = 0; b < count; b += 1)
                {
                    if (excluded && screens[b].invalid)
                    {
                        continue;
                    }
                    int votes = screens[b].votes[j][i][shift];
                    none += votes == 0;
                    partial += votes < BUSTER_CANDIDATE;
                }
                fprintf(f, "%d\t%d\t%d\t%s\t%s", g->level, g->pad, shift, methods[j], shift ? "case_miss" : "false_veto");
                interval(f, shift ? none : count - excluded - none, count - excluded);
                if (shift)
                {
                    fprintf(f, "%d\t%d\t%d\t%s\tany_pair_miss", g->level, g->pad, shift, methods[j]);
                    interval(f, partial, count - excluded);
                }
            }
        }
    }
    finish_file(f);
}

static void evaluate_screens(const Group* batch, int count)
{
    int excluded = 0;
    if (count == BUSTER_TEST)
    {
        exceptions = output("exceptions.tsv", "block\tlevel\tpad\tround0\tslot0\tself_major\n");
    }
    rates = output("rates.tsv", "sample\tevent\tmethod\tx\tn\trate\tlow\thigh\n");
    cells = output("contrasts.tsv", "block\tlevel\tpad\tcontrol\td_median\td_sum\td_mean\told\tproposed\n");
    blocks = output("blocks.tsv", "block\tmedian\tmean\tstrict_loss\tabove_138\told_stop\tcombined_stop\tinvalid\n");
    sequence = output("paired.tsv", "sample\tfrom\tto\tneither\tmedian_only\tmean_only\tboth\n");
    for (int id = 0; id < count; id += 1)
    {
        Screen* s = &screens[id];
        for (int i = 0; i < BUSTER_CASES; i += 1)
        {
            read_case(id, i, &batch[i], s);
        }
        excluded += s->invalid;
        bool guard = s->strict || s->ceiling;
        fprintf(blocks, "A%03d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", id, s->veto[0], s->veto[1],
                s->strict, s->ceiling, s->veto[0] || guard, s->veto[1] || guard, s->invalid);
    }
    const char* label = count == BUSTER_TEST ? "holdout" : "archive";
    for (int i = 0; i < count; i += 10)
    {
        summarize_screens(label, i, i + 10, false);
    }
    if (count < BUSTER_TEST)
    {
        summarize_screens("early", 0, 50, false);
        summarize_screens("late", 50, 100, false);
    }
    summarize_screens(label, 0, count, false);
    sensitivity(batch, count, 0);
    if (count == BUSTER_TEST)
    {
        finish_file(exceptions);
        check(excluded == 2, "recorded launcher exceptions");
        summarize_screens("clean", 0, count, true);
        sensitivity(batch, count, excluded);
    }
    finish_file(sequence);
    finish_file(blocks);
    finish_file(cells);
    finish_file(rates);
}

#include "positions.h"
#include "historical.h"

int main(int argc, char** argv)
{
    check(argc == 2 || argc == 3, "usage: analyze archive | holdout MEASUREMENTS");
    bool fresh = !strcmp(argv[1], "holdout");
    check((fresh && argc == 3) || (!strcmp(argv[1], "archive") && argc == 2), "mode");
    test_boundary();
    check(!flagged(-28) && !flagged(0) && !flagged(14) && flagged(15) && flagged(28), "half-fault boundary");
    Group batch[BUSTER_GROUPS] = { 0 };
    check(groups(0, batch) == BUSTER_CASES, "five cases");
    ranks = output("ranks.tsv", "block\tlevel\tpad\trole\tsum\tmin\trank14\trank15\tmax\tmedian\n");
    if (fresh)
    {
        positions(batch);
        measured(batch, argv[2]);
    }
    evaluate_screens(batch, fresh ? BUSTER_TEST : 100);
    finish_file(ranks);
    check(used == (fresh ? 28360 : 14000), "copy count");
    printf("Verified %d distinct copies in %s.\n", used, argv[1]);
    return 0;
}
