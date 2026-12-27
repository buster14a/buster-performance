// Read completed cells only. Use wf_bench's own receipt, round checks and ratios.
// Pull out the absolute times underlying those ratios. Only --sweep report decides the gate.
#define main measurement_main
#include <buster/tools/dev/bench.c>
#undef main
#include <assert.h>

static void show(const char* root, const WfsSettings* settings, WfsCell cell, WfsRatio checked)
{
    const char* name = wfs_name(settings, cell);
    FILE* f = fopen(wfb_text("%s/raw/%s.raw", root, name), "r");
    assert(f != NULL && checked.read);
    WfsSamples samples = { 0 };
    char line[512];
    int count = 0;
    while (fgets(line, sizeof(line), f))
    {
        int round, slot;
        if (sscanf(line, "sample round=%d slot=%d", &round, &slot) == 2 && slot % 2 == 1)
        {
            unsigned arm = (slot / 2) % BUSTER_WFS_ARMS;
            unsigned copy = (slot / 2) / BUSTER_WFS_ARMS;
            samples.self[arm][copy][round - 1] = strtoull(strstr(line, "wall_ns=") + 8, NULL, 10);
            count++;
        }
    }
    fclose(f);
    int copies = wfs_copies(cell);
    assert(count == 4 * copies * checked.rounds);
    double mean[2] = { 0 };
    for (unsigned arm = 0; arm < BUSTER_WFS_ARMS; arm++)
    {
        for (int copy = 0; copy < copies; copy++)
        {
            mean[arm == 1 || arm == 2] += wfb_median_u64(samples.self[arm][copy], checked.rounds) / (2 * copies);
        }
    }
    assert(fabs(mean[1] / mean[0] - checked.ratio) < 1e-10);
    printf("%s\t%s\t%s\t%d\t%d\t%.1f\t%.1f\t%.1f\t%.6f\t%.6f\t%.6f\n", settings->corpora[cell.corpus],
           wfs_pads[cell.pad], cell.again ? "retest" : "first", checked.rounds, 2 * copies,
           mean[0], mean[1], mean[1] - mean[0], checked.ratio, checked.control, checked.spread);
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    const WfsSettings settings = wfs_settings(wfs_plain(argv[1]));
    puts("corpus\tpad\tpass\trounds\tcopies\tbase_ns\thead_ns\tdelta_ns\tratio\tcontrol\tspread");
    int missing = 0;
    for (uint32_t i = 0; i < BUSTER_WFS_PADS; i++)
    {
        for (uint32_t j = 0; j < settings.corpus_count; j++)
        {
            WfsCell cell = { .pad = i, .corpus = j };
            WfsRatio result = wfs_ratio(argv[2], &settings, cell);
            if (result.read)
            {
                show(argv[2], &settings, cell, result);
                if (result.ratio > BUSTER_WFS_LIMIT)
                {
                    cell.again = true;
                    result = wfs_ratio(argv[2], &settings, cell);
                    if (result.read)
                    {
                        show(argv[2], &settings, cell, result);
                    }
                }
            }
            missing += !result.read;
        }
    }
    return missing > 0 ? 3 : 0;
}
