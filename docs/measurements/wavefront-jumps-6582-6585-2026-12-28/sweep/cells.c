// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Read-only breakdown for #6582 and #6585. Only wf_bench --sweep report decides the gate.
#define main archived_bench_main
#include <buster/tools/dev/bench.c>
#undef main

typedef struct Observation Observation;
struct Observation
{
    uint64_t wall[BUSTER_WFS_ROUNDS];
    uint64_t faults[BUSTER_WFS_ROUNDS];
    uint64_t rss[BUSTER_WFS_ROUNDS];
};

static bool describe_cell(const char* root, const WfsSettings* settings, WfsCell cell, WfsRatio ratio)
{
    Observation data[BUSTER_WFS_ARMS][BUSTER_WFS_COPIES_AGAIN][2];
    const int copies = wfs_copies(cell);
    const char* const name = wfs_name(settings, cell);
    FILE* const file = fopen(wfb_text("%s/raw/%s.raw", root, name), "r");
    char line[512];
    int count = 0;
    bool ok = file != NULL;
    while (ok && fgets(line, sizeof(line), file) != NULL)
    {
        if (strncmp(line, "sample ", 7u) == 0)
        {
            int round, slot, copy;
            unsigned long long ns, faults, rss;
            int fields = sscanf(line, "sample round=%d slot=%d label=%*s prev=%*s state=%*s wall_ns=%llu faults=%llu rss_kb=%llu copy=%d",
                                &round, &slot, &ns, &faults, &rss, &copy);
            ok = fields == 6 && round == 1 + count / (8 * copies) && slot == count % (8 * copies) && copy == slot / 8 &&
                 round <= ratio.rounds;
            if (ok)
            {
                Observation* const obs = &data[(slot / 2) % 4][copy][slot % 2];
                obs->wall[round - 1] = ns;
                obs->faults[round - 1] = faults;
                obs->rss[round - 1] = rss;
                count += 1;
            }
        }
    }
    if (file != NULL)
    {
        ok = fclose(file) == 0 && ok;
    }
    ok = ok && count == 8 * copies * ratio.rounds;
    double wall[2][2] = { { 0 } };
    double faults[2] = { 0 };
    double rss[2] = { 0 };
    for (int arm = 0; arm < 4 && ok; arm += 1)
    {
        const int version = arm == 0 || arm == 3 ? 0 : 1;
        for (int copy = 0; copy < copies; copy += 1)
        {
            const Observation* const run = data[arm][copy];
            wall[version][0] += wfb_median_u64(run[0].wall, ratio.rounds);
            wall[version][1] += wfb_median_u64(run[1].wall, ratio.rounds);
            faults[version] += wfb_median_u64(run[1].faults, ratio.rounds);
            rss[version] += wfb_median_u64(run[1].rss, ratio.rounds);
        }
    }
    ok = ok && wall[0][1] > 0 && wall[0][0] > 0 && ratio.ratio == wall[1][1] / wall[0][1];
    if (ok)
    {
        const double n = 2.0 * copies;
        printf("%s\t%s\t%s\t%d\t%d\t%.1f\t%.1f\t%.7f\t%.7f\t%.7f\t%.7f\t%.2f\t%.2f\t%.2f\t%.2f\n", settings->corpora[cell.corpus],
               wfs_pads[cell.pad], cell.again ? "retest" : "first", ratio.rounds, 2 * copies, wall[0][1] / n, wall[1][1] / n,
               ratio.ratio, wall[1][0] / wall[0][0], ratio.control, ratio.spread, faults[0] / n, faults[1] / n, rss[0] / n, rss[1] / n);
    }
    return ok;
}

int main(int argc, char** argv)
{
    bool ok = argc == 2 || argc == 3;
    if (ok)
    {
        const WfsSettings settings = wfs_settings(wfs_plain(argv[1]));
        const char* const root = argc == 3 ? argv[2] : argv[1];
        const uint32_t count = BUSTER_WFS_PADS * settings.corpus_count;
        puts("corpus\tpad\tpass\trounds\tcopies_per_build\tbase_ns\thead_ns\tself_ratio\tother_ratio\tcontrol\tspread\tbase_faults\thead_faults\tbase_kib\thead_kib");
        for (uint32_t i = 0u; ok && i < 2u * count; i += 1u)
        {
            const WfsCell cell = {
                .index = i,
                .pad = i % count / settings.corpus_count,
                .corpus = i % settings.corpus_count,
                .again = i >= count,
            };
            const WfsRatio ratio = wfs_ratio(root, &settings, cell);
            if (ratio.read)
            {
                ok = describe_cell(root, &settings, cell, ratio);
            }
            else if (access(wfb_text("%s/raw/%s.raw", root, wfs_name(&settings, cell)), F_OK) == 0)
            {
                ok = false;
            }
        }
    }
    return ok ? 0 : 1;
}
