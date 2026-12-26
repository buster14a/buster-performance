// Feed each balanced 25-round control back through #6512's actual sweep reader.
// Only the measured slots enter the gate. Other fields are placeholders for fields not collected.
#define main wf_bench_cli_main
#include "wf_bench.c"
#undef main
#include <assert.h>

static int width_index(int phase, int workers)
{
    return phase == 2 ? 4 : workers == 1 ? 0 : workers == 2 ? 1 : workers == 4 ? 2 : 3;
}

int main(void)
{
    int checks = 0;
    int seen[5][8][2] = { 0 };
    double ratios[5][8][2] = { 0 };
    for (int cpu = 0; cpu < 8; cpu += 1)
    {
        char file[128];
        snprintf(file, sizeof(file), "times-%d.tsv", cpu);
        FILE* in = fopen(file, "r");
        assert(in != NULL);
        int phase;
        int workers;
        int processor;
        int r;
        char name[16];
        double busy;
        FILE* raw = NULL;
        const char* receipt = "complete sweep=control cell=paired copies=2";
        while (fscanf(in, "%d%d%d%15s%d%lf", &phase, &workers, &processor, name, &r, &busy) == 6)
        {
            assert(cpu == processor);
            if (r == 1)
            {
                assert(raw == NULL);
                raw = tmpfile();
            }
            assert(raw != NULL);
            for (int slot = 0; slot < 16; slot += 1)
            {
                unsigned long long ns;
                assert(fscanf(in, "%llu", &ns) == 1 && ns != 0);
                const int unit = slot / 2;
                const int prev = (slot % 2 == 0 ? unit + 7 : unit) % 8;
                fprintf(raw, "sample round=%d slot=%d label=%s prev=%s state=%s wall_ns=%llu faults=0 rss_kb=0 copy=%d prev_copy=%d\n", r, slot, wfs_labels[unit % 4],
                        wfs_labels[prev % 4], slot % 2 == 0 ? "other" : "self", ns, unit / 4, prev / 4);
            }
            if (r == 25)
            {
                fprintf(raw, "%s rounds=25\n", receipt);
                rewind(raw);
                const WfsRatio value = wfs_read(raw, receipt, 2);
                assert(value.read && value.rounds == 25 && fclose(raw) == 0);
                raw = NULL;
                const int i = width_index(phase, workers);
                const int p = strcmp(name, "shell") == 0;
                assert(!seen[i][cpu][p]);
                seen[i][cpu][p] = 1;
                ratios[i][cpu][p] = (value.ratio - 1) * 100;
                checks++;
            }
        }
        assert(feof(in) && fclose(in) == 0 && raw == NULL);
    }

    FILE* csv = fopen("core-calibration.csv", "r");
    char line[1024];
    assert(csv != NULL && fgets(line, sizeof(line), csv) != NULL);
    int matched = 0;
    while (fgets(line, sizeof(line), csv))
    {
        char phase[32];
        int workers;
        int cpu;
        char name[32];
        double delta;
        assert(sscanf(line, "%31[^,],%d,%d,%31[^,],%*f,%*d,%*f,%lf", phase, &workers, &cpu, name, &delta) == 5);
        const int i = width_index(strcmp(phase, "repeat") == 0 ? 2 : 0, workers);
        const int p = strcmp(name, "shell") == 0;
        assert(seen[i][cpu][p] && fabs(ratios[i][cpu][p] - delta) <= 0.0000051);
        seen[i][cpu][p] = 0;
        matched++;
    }
    assert(feof(csv) && fclose(csv) == 0 && matched == checks);
    printf("Verified all %d control comparisons with the production 25-round ratio reader.\n", matched);
    return 0;
}
