// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read the untraced intervention only. Two names for one executable choose
// the parent read. Every triplet in both conditions uses one t7s copy.
#define main archived_decide
#include "read_touch.inc"
#undef main
#include <math.h>

enum
{
    BUSTER_BLOCKS = 12,
    BUSTER_CONTRASTS = 8,
    BUSTER_VISITS = 3,
};

static int totals[3][BUSTER_CONTRASTS][BUSTER_BLOCKS];
static FILE* log_file;

static void read_pair(int id, int p, const Group* direct)
{
    static const char* const order[] = { "012", "021", "102", "120", "201", "210" };
    static const int lengths[] = { 23, 25, 28 };
    int at[] = { 1, 2, p == 2 ? 20 : 17 };
    char path[BUSTER_PATH];
    int n = snprintf(path, sizeof(path), "touch/records/T%03d/position-%d.log", id, direct->pad);
    format_path(path, sizeof(path), n);
    Record r = { .file = fopen(path, "r"), .arms = 1 };
    check(r.file != NULL, path);
    copies(&r, id, direct);
    Group g = *direct;
    g.count = lengths[p];
    int sum[2][3] = { 0 };
    int first[2] = { 0 };
    int parent[2] = { 0 };
    int first_arm[3] = { 0 };
    for (int i = 0; i < BUSTER_REPEATS; i += 1)
    {
        const char* visit = order[(i + id) % 6];
        for (int j = 0; j < BUSTER_VISITS; j += 1)
        {
            int k = visit[j] - '0';
            g.list[0] = "FBL"[k];
            digest("lists.sha256", g.list, r.list_hash);
            for (int a = 0; a < 2; a += 1)
            {
                prime = (id / 6 + i + p + a) % 2;
                first_arm[k] += a == 0 && prime;
                read_line(&r);
                match(&r, "# list %s %d %s\n", g.list, g.count, r.list_hash);
                launch(&r, 0, &g, i, 0);
                parent[prime] += parent_change;
                first[prime] += r.samples[0][0][i];
                sum[prime][k] += r.samples[at[k] - 1][0][i];
            }
        }
    }
    read_line(&r);
    match(&r, "# end %d\n", 6 * BUSTER_REPEATS * g.count);
    check(fgetc(r.file) == EOF && !ferror(r.file) && !fclose(r.file), "end of stream");
    fprintf(log_file, "T%03d\t%d", id, g.pad);
    for (int a = 0; a < 2; a += 1)
    {
        fprintf(log_file, "\t%d\t%d\t%d\t%d\t%d",
                sum[a][0], sum[a][1], sum[a][2], first[a], parent[a]);
    }
    fputc('\n', log_file);
    for (int k = 0; k < BUSTER_VISITS; k += 1)
    {
        totals[p][k][id] = sum[0][k] - sum[1][k];
        check(first_arm[k] == 14, "unbalanced read order");
    }
    totals[p][3][id] = sum[0][0] - sum[0][1];
    totals[p][4][id] = sum[1][0] - sum[1][1];
    totals[p][5][id] = totals[p][3][id] - totals[p][4][id];
    totals[p][6][id] = first[0] - first[1];
    totals[p][7][id] = parent[1] - parent[0];
}

int main(void)
{
    static const char* const effect[] = {
        "F_other-prime", "B_other-prime", "L_other-prime",
        "other_F-B", "prime_F-B", "change_F-B", "all_first_other-prime", "parent_prime-other",
    };
    Group batch[BUSTER_GROUPS] = { 0 };
    check(groups(0, batch) == 5, "group list");
    log_file = fopen("touch-sums.tsv", "wx");
    FILE* out = fopen("touch-effects.tsv", "wx");
    FILE* counts = fopen("parent.tsv", "wx");
    check(log_file && out && counts, "tables");
    fputs("block\tpad\tother_F\tother_B\tother_L\tother_first\tother_parent\tprime_F\tprime_B\tprime_L\tprime_first\tprime_parent\n", log_file);
    fputs("pad\tcontrast\tblocks\tmean\tlow\thigh\n", out);
    for (int p = 0; p < 3; p += 1)
    {
        for (int id = 0; id < BUSTER_BLOCKS; id += 1)
        {
            read_pair(id, p, &batch[p]);
        }
        for (int c = 0; c < BUSTER_CONTRASTS; c += 1)
        {
            const double n = BUSTER_BLOCKS;
            double sum = 0;
            double sq = 0;
            for (int i = 0; i < BUSTER_BLOCKS; i += 1)
            {
                double d = totals[p][c][i] / (c >= 6 ? 84. : 28.);
                sum += d;
                sq += d * d;
            }
            double mean = sum / n;
            double half = 2.200985160082949 * sqrt(fmax(0, sq - sum * mean) / (n * (n - 1)));
            fprintf(out, "%d\t%s\t%d\t%.6f\t%.6f\t%.6f\n", batch[p].pad, effect[c],
                    BUSTER_BLOCKS, mean, mean - half, mean + half);
        }
    }
    check(used == 144, "intervention copies");
    fputs("read\tdelta_zero\tdelta_one\tdelta_larger\n", counts);
    for (int a = 0; a < 2; a += 1)
    {
        check(reads[a][0] + reads[a][1] + reads[a][2] == 3024, "read count");
        fprintf(counts, "%s\t%d\t%d\t%d\n", a ? "execve" : "addopen", reads[a][0], reads[a][1], reads[a][2]);
    }
    check(!ferror(counts) && !ferror(log_file) && !ferror(out), "table output");
    check(!fclose(counts) && !fclose(log_file) && !fclose(out), "closing output");
    return 0;
}
