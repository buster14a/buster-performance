// Supplement wf_bench --sweep report with absolute wall times from the same raw files.
// For the non-compiler control, use "wall controls/empty 13". For a sweep, use "wall sweep".
#define main wf_bench_original_main
#include "wf_bench.c"
#undef main

typedef struct
{
    double main;
    double head;
    double first;
    double second;
} Times;

static Times read_times(const char* path, int rounds, int copies)
{
    FILE* file = fopen(path, "r");
    if (file == NULL || rounds <= 0 || rounds > 100 || copies > 4)
    {
        wfb_corpora_die("cannot read %s", path);
    }
    uint64_t ns[4][4][100] = { 0 };
    char line[512];
    int count = 0;
    while (fgets(line, sizeof(line), file))
    {
        int round, slot, copy;
        char arm[64], state[64];
        unsigned long long time;
        if (strncmp(line, "sample ", 7u) == 0)
        {
            if (sscanf(line, "sample round=%d slot=%d label=%63s prev=%*s state=%63s wall_ns=%llu faults=%*d rss_kb=%*d copy=%d",
                       &round, &slot, arm, state, &time, &copy) != 6 ||
                round != count / (8 * copies) + 1 || round > rounds || slot != count % (8 * copies) || copy != slot / 8 ||
                strcmp(arm, wfs_labels[slot / 2 % 4]) != 0 || strcmp(state, slot % 2 ? "self" : "other") != 0 || time == 0)
            {
                wfb_corpora_die("invalid row in %s", path);
            }
            if (slot % 2)
            {
                ns[slot / 2 % 4][copy][round - 1] = time;
            }
            ++count;
        }
    }
    if (count != 8 * rounds * copies || ferror(file) || fclose(file))
    {
        wfb_corpora_die("missing rows in %s", path);
    }
    double sums[4] = { 0 };
    for (int a = 0; a < 4; ++a)
    {
        for (int c = 0; c < copies; ++c)
        {
            sums[a] += wfb_median_u64(ns[a][c], rounds) / copies;
        }
    }
    return (Times){
        .main = (sums[0] + sums[3]) / 2.0,
        .head = (sums[1] + sums[2]) / 2.0,
        .first = sums[1],
        .second = sums[2],
    };
}

int main(int argc, char** argv)
{
    if (argc == 3)
    {
        puts("project\tmain_ms\thead_ms\tfirst_head_us\tsecond_head_us\tratio");
        for (uint32_t i = 0; i < WF_CORPORA; i += 1u)
        {
            const char* const name = wf_corpus_kinds[i].label;
            const Times t = read_times(wfb_text("%s/%s.raw", argv[1], name), atoi(argv[2]), 2);
            printf("%s\t%.6f\t%.6f\t%.3f\t%.3f\t%.6f\n", name, t.main / 1e6, t.head / 1e6, t.first / 1e3, t.second / 1e3, t.head / t.main);
        }
    }
    else if (argc == 2)
    {
        const WfsSettings s = wfs_settings(argv[1]);
        puts("project\tmain_ms\thead_ms\tmean_ratio\tthroughput_gain_pct\tmin_ratio\tmax_ratio\tpads_faster\tretimed");
        double sum = 0.0;
        for (uint32_t i = 0; i < s.corpus_count; ++i)
        {
            double b = 0.0, h = 0.0, r = 0.0, hi = 0.0, lo = 1e10;
            int faster = 0, retimed = 0;
            for (uint32_t j = 0; j < BUSTER_WFS_PADS; ++j)
            {
                WfsCell cell = { .pad = j, .corpus = i };
                WfsRatio ratio = wfs_ratio(argv[1], &s, cell);
                if (ratio.ratio > BUSTER_WFS_LIMIT)
                {
                    cell.again = true;
                    ratio = wfs_ratio(argv[1], &s, cell);
                    ++retimed;
                }
                if (!ratio.read)
                {
                    wfb_corpora_die("missing receipt in %s", wfs_name(&s, cell));
                }
                const Times t = read_times(wfb_text("%s/raw/%s.raw", argv[1], wfs_name(&s, cell)), BUSTER_WFS_ROUNDS, wfs_copies(cell));
                if (fabs(t.head / t.main - ratio.ratio) > 1e-10)
                {
                    wfb_corpora_die("disagrees with wf_bench");
                }
                b += t.main;
                h += t.head;
                r += ratio.ratio;
                hi = fmax(hi, ratio.ratio);
                lo = fmin(lo, ratio.ratio);
                faster += ratio.ratio < 1;
            }
            r /= BUSTER_WFS_PADS;
            sum += log(r);
            printf("%s\t%.6f\t%.6f\t%.6f\t%+.3f\t%.6f\t%.6f\t%d\t%d\n", s.corpora[i],
                   b / (1e6 * BUSTER_WFS_PADS), h / (1e6 * BUSTER_WFS_PADS), r, 100.0 / r - 100.0, lo, hi, faster, retimed);
        }
        fprintf(stderr, "Equal-project throughput geomean = %.6f\n", exp(-sum / s.corpus_count));
    }
    else
    {
        wfb_corpora_die("wall SWEEP or wall CONTROL ROUNDS");
    }
    return 0;
}
