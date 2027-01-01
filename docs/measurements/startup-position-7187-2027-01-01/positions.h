// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// F, B and L are always the same executable within a triplet. Pair before
// taking uncertainty across blocks. Filler counts are verified but not scored.
static const int lengths[] = { 23, 25, 28 };
static const int later[] = { 17, 17, 20 };
static const char* const labels[] = { "F", "B", "L" };
static int target[BUSTER_DIRECT][BUSTER_PAIRS][3][BUSTER_REPEATS];

static void read_position(int id, int index, const Group* direct)
{
    static const char* const order[] = { "012", "021", "102", "120", "201", "210" };
    int at[] = { 1, 2, later[index] };
    char path[BUSTER_PATH];
    int n = snprintf(path, sizeof(path), "records/P%03d/position-%d.log", id, direct->pad);
    format_path(path, sizeof(path), n);
    Record r = { .file = fopen(path, "r"), .arms = 1 };
    check(r.file != NULL, path);
    copies(&r, id, direct);
    Group g = *direct;
    g.count = lengths[index];
    for (int i = 0; i < BUSTER_REPEATS; i += 1)
    {
        const char* visit = order[(i + id) % 6];
        for (int j = 0; j < 3; j += 1)
        {
            int k = visit[j] - '0';
            g.list[0] = labels[k][0];
            digest("lists.sha256", g.list, r.list_hash);
            read_line(&r);
            match(&r, "# list %s %d %s\n", g.list, g.count, r.list_hash);
            launch(&r, 0, &g, i, 0);
            target[index][id][k][i] = r.samples[at[k] - 1][0][i];
        }
    }
    close_record(&r, BUSTER_REPEATS * 3 * g.count);
}

static void positions(const Group* batch)
{
    FILE* f = output("positions.tsv", "block\tpad\tlength\tlater\tF\tB\tL\tF-B\tF-L\tB-L\tsum_F\tsum_B\tsum_L\n");
    FILE* h = output("histogram.tsv", "pad\tposition\tminor\tfrequency\n");
    FILE* e = output("effects.tsv", "pad\tpair\tmedian\tpositive\ttie\tnegative\tmean\tlow\thigh\n");
    FILE* o = output("orders.tsv", "pad\tblock_mod6\tpair\tmedian\tmean\n");
    for (int p = 0; p < BUSTER_DIRECT; p += 1)
    {
        const Group* g = &batch[p];
        int hist[3][10000] = { 0 };
        int med[BUSTER_PAIRS][3];
        int sums[BUSTER_PAIRS][3];
        for (int id = 0; id < BUSTER_PAIRS; id += 1)
        {
            read_position(id, p, g);
            fprintf(f, "P%03d\t%d\t%d\t%d", id, g->pad, lengths[p], later[p]);
            for (int k = 0; k < 3; k += 1)
            {
                const int* counts = target[p][id][k];
                med[id][k] = report_rank('P', id, g, labels[k], counts);
                sums[id][k] = total(counts);
                fprintf(f, "\t%.1f", med[id][k] / 2.);
                for (int i = 0; i < BUSTER_REPEATS; i += 1)
                {
                    hist[k][counts[i]] += 1;
                }
            }
            int* m = med[id];
            fprintf(f, "\t%.1f\t%.1f\t%.1f\t%d\t%d\t%d\n", (m[0] - m[1]) / 2.,
                    (m[0] - m[2]) / 2., (m[1] - m[2]) / 2., sums[id][0], sums[id][1], sums[id][2]);
        }
        for (int a = 0; a < 3; a += 1)
        {
            for (int x = 0; x < 10000; x += 1)
            {
                if (hist[a][x])
                {
                    fprintf(h, "%d\t%s\t%d\t%d\n", g->pad, labels[a], x, hist[a][x]);
                }
            }
            for (int b = a + 1; b < 3; b += 1)
            {
                int d[BUSTER_PAIRS];
                int signs[3] = { 0 };
                double sum = 0;
                double sq = 0;
                for (int start = 0; start < 6; start += 1)
                {
                    int stratum[5];
                    int sub = 0;
                    for (int j = 0; j < 5; j += 1)
                    {
                        int id = start + j * 6;
                        int diff = med[id][a] - med[id][b];
                        d[id] = diff;
                        stratum[j] = diff;
                        signs[1 + (diff > 0) - (diff < 0)] += 1;
                        int ds = sums[id][a] - sums[id][b];
                        sub += ds;
                        double x = ds / (double)BUSTER_REPEATS;
                        sum += x;
                        sq += x * x;
                    }
                    qsort(stratum, 5, sizeof(int), compare);
                    fprintf(o, "%d\t%d\t%s-%s\t%.1f\t%.6f\n", g->pad, start, labels[a], labels[b],
                            stratum[2] / 2., sub / (5. * BUSTER_REPEATS));
                }
                qsort(d, BUSTER_PAIRS, sizeof(int), compare);
                const double n = BUSTER_PAIRS;
                double mean = sum / n;
                double half = 2.045229642132703 * sqrt(fmax(0, sq - sum * mean) / (n * (n - 1)));
                fprintf(e, "%d\t%s-%s\t%.2f\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\n",
                        g->pad, labels[a], labels[b], (d[14] + d[15]) / 4., signs[2], signs[1], signs[0],
                        mean, mean - half, mean + half);
            }
        }
    }
    finish_file(f);
    finish_file(h);
    finish_file(e);
    finish_file(o);
}
