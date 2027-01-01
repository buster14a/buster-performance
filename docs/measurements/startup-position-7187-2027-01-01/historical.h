// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use only within-stream contrasts. All twelve raw streams are separately
// pinned. The same singleton acquisition contains both inputs.
static const char* const source[] = { "directive-helpers", "startup-00129", "relink-qualification", "startup-00162" };
static const char* const effect[] = { "direct_plus1", "optimized_plus2", "optimized_reverse1", "direct_pad0" };

typedef struct Counts Counts;
struct Counts
{
    int arms;
    int seen[BUSTER_ARMS];
    int data[BUSTER_ARMS][BUSTER_REPEATS];
};

typedef struct Result Result;
struct Result
{
    int comparisons;
    int detected[BUSTER_RULES];
};

static Result results[4][4];
static FILE* history;

static void read_prior(Counts* c, const char* parent, int run, const Group* g)
{
    char path[2048];
    char list[32];
    int index = 1;
    int length = 1;
    if (run == 2)
    {
        int p = g->pad == 0 ? 0 : (g->pad == 3168 ? 1 : 2);
        index = later[p];
        length = lengths[p];
        snprintf(list, sizeof(list), "f0-%d", g->pad);
    }
    else if (run < 2)
    {
        length = g->pad == 1584 ? 2 : 1;
        snprintf(list, sizeof(list), "first-%d", g->pad);
    }
    else
    {
        snprintf(list, sizeof(list), "%s", g->list);
    }
    int n = snprintf(path, sizeof(path), "%s/%s-7187-2027-01-01/raw/00-%s.log", parent, source[run], list);
    format_path(path, sizeof(path), n);
    Record r = { .file = fopen(path, "r") };
    check(r.file != NULL, path);
    read_line(&r);
    int level;
    int pad;
    int count;
    char tag[32];
    check(sscanf(r.line, "# block 0 O%1d pad %4d list %31s %3d", &level, &pad, tag, &count) == 4 &&
          level == g->level && pad == g->pad && !strcmp(tag, list) && count == length, "historical header");
    c->arms = 4 + run;
    for (int i = 0; i < c->arms * BUSTER_COPIES; i += 1)
    {
        read_line(&r);
        check(!strncmp(r.line, "# copy ", 7), "historical copy");
    }
    for (int i = 0; i < BUSTER_REPEATS; i += 1)
    {
        for (int pos = 0; pos < c->arms; pos += 1)
        {
            read_line(&r);
            char role[8];
            check(sscanf(r.line, "# slot %*d %*d %*d %7s", role) == 1, "slot");
            int a = 0;
            while (a < BUSTER_ARMS && strcmp(role, names[a]))
            {
                a += 1;
            }
            check(a < BUSTER_ARMS && c->seen[a] == i, "historical arm");
            c->seen[a] += 1;
            match(&r, "# slot %d %d %d %s %d\n", i / 4, i % 4, pos, names[a], (i / 4 + i % 4) % 4);
            for (int j = 1; j <= length; j += 1)
            {
                int row;
                int minor;
                int major;
                int size;
                read_line(&r);
                check(sscanf(r.line, "%3d%6d%6d%9d", &row, &minor, &major, &size) == 4 &&
                      row == j && minor > 0 && !major && size > 0, "historical row");
                if (j == index)
                {
                    c->data[a][i] = minor;
                }
            }
            read_line(&r);
            check(!strncmp(r.line, "VERIFY_START ", 13), "prior start");
            read_line(&r);
            check(!strncmp(r.line, "VERIFY_DONE ", 12), "prior completion");
            read_line(&r);
            check(!strncmp(r.line, "RUSAGE ", 7), "prior rusage");
        }
    }
    close_record(&r, c->arms * BUSTER_REPEATS * length);
}

static void contrast(const Counts* c, int run, const Group* g, int kind, int a, int b)
{
    check(c->seen[a] == BUSTER_REPEATS && c->seen[b] == BUSTER_REPEATS, "missing historical pair");
    int sum = 0;
    for (int i = 0; i < BUSTER_REPEATS; i += 1)
    {
        sum += c->data[a][i] - c->data[b][i];
    }
    int ma = median2(c->data[a]);
    int mb = median2(c->data[b]);
    fprintf(history, "%s\t%s\t%05d.c\t%d\t%s\t%s\t%.1f\t%.1f\t%d\t%d\t%d\t%.6f\t%d\t%d\n",
            source[run], effect[kind], g->inputs[0], g->pad, names[a], names[b], ma / 2., mb / 2.,
            total(c->data[a]), total(c->data[b]), sum, sum / 28., ma > mb, flagged(sum));
    Result* t = &results[kind][run];
    t->comparisons += 1;
    t->detected[BUSTER_RANK] += ma > mb;
    t->detected[BUSTER_MEAN] += flagged(sum);
}

static void measured(const Group* batch, const char* parent)
{
    history = output("measured.tsv", "run\teffect\tinput\tpad\ta\tb\tmedian_a\tmedian_b\tsum_a\tsum_b\td_sum\td_mean\told\tproposed\n");
    for (int run = 0; run < 4; run += 1)
    {
        int first = run < 2 ? 3 : 0;
        int end = run == 2 ? 3 : BUSTER_CASES;
        for (int i = first; i < end; i += 1)
        {
            const Group* g = &batch[i];
            Counts c = { 0 };
            read_prior(&c, parent, run, g);
            if (!g->level)
            {
                for (int b = 0; b < 4; b += 1)
                {
                    contrast(&c, run, g, g->pad ? 0 : 3, 4, b);
                    contrast(&c, run, g, g->pad ? 0 : 3, 6, b);
                }
            }
            else
            {
                contrast(&c, run, g, 1, 3, 2);
                contrast(&c, run, g, 1, 1, 0);
                if (run != 0)
                {
                    contrast(&c, run, g, 2, 2, 6);
                }
                if (run == 3)
                {
                    contrast(&c, run, g, 2, 2, 5);
                }
            }
        }
    }
    finish_file(history);
    FILE* f = output("measured-risk.tsv", "effect\tmethod\tpairs\tflagged\tevent\tx\tn\trate\tlow\thigh\n");
    FILE* by = output("measured-blocks.tsv", "effect\trun\tpairs\tmedian_flags\tmean_flags\n");
    for (int k = 0; k < 4; k += 1)
    {
        for (int rule = 0; rule < BUSTER_RULES; rule += 1)
        {
            int n = 0;
            int pairs = 0;
            int hits = 0;
            int missed = 0;
            int none = 0;
            for (int run = 0; run < 4; run += 1)
            {
                const Result* t = &results[k][run];
                if (t->comparisons)
                {
                    if (rule == 0)
                    {
                        fprintf(by, "%s\t%s\t%d\t%d\t%d\n", effect[k], source[run], t->comparisons, t->detected[0], t->detected[1]);
                    }
                    n += 1;
                    pairs += t->comparisons;
                    hits += t->detected[rule];
                    missed += t->detected[rule] < t->comparisons;
                    none += t->detected[rule] == 0;
                }
            }
            check(n == (k == 1 ? 3 : 2) && pairs == (int[]){ 32, 12, 6, 16 }[k], "historical coverage");
            if (k == 3)
            {
                fprintf(f, "%s\t%s\t%d\t%d\tany_pad0_flag", effect[k], methods[rule], pairs, hits);
                interval(f, n - none, n);
            }
            else
            {
                fprintf(f, "%s\t%s\t%d\t%d\tany_pair_miss", effect[k], methods[rule], pairs, hits);
                interval(f, missed, n);
                fprintf(f, "%s\t%s\t%d\t%d\tcomplete_miss", effect[k], methods[rule], pairs, hits);
                interval(f, none, n);
            }
        }
    }
    finish_file(f);
    finish_file(by);
}
