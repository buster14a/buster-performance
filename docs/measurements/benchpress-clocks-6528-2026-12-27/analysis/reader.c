// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Compile twice, with -I pointing at each revision's src/buster/tools/dev. No measurement.
// argv[1] contains manifest, machine (same label for both readers) and raw/. Keep the real
// table and status on stdout and exit. argv[2] receives only cells the production reader accepted.
#define main bench_main
#include "bench.c"
#undef main
#include <inttypes.h>

typedef struct
{
    uint64_t first;
    uint64_t warm;
    uint64_t sampled;
    int rounds;
    int retests;
    int accepted;
    int short_first;
} Totals;

static void sum_raw(const char* path, uint64_t ns[3])
{
    FILE* f = fopen(path, "r");
    char line[512];
    if (f == NULL)
    {
        exit(2);
    }
    while (fgets(line, sizeof(line), f))
    {
        char* time = strstr(line, " wall_ns=");
        if (time)
        {
            const unsigned group = !strncmp(line, "first ", 6) ? 0u : !strncmp(line, "warmup ", 7) ? 1u : 2u;
            ns[group] += strtoull(time + 9, NULL, 10);
        }
    }
    if (ferror(f) || fclose(f))
    {
        exit(2);
    }
}

static void index_cells(FILE* out, const char* dir, const WfsSettings* s, int result)
{
    const uint32_t count = BUSTER_WFS_PADS * s->corpus_count;
    Totals t = { 0 };
    for (uint32_t i = 0; i < 2 * count; i++)
    {
        WfsCell c = { .index = i, .pad = i % count / s->corpus_count, .corpus = i % s->corpus_count };
        if (i < count || wfs_ratio(dir, s, c).ratio > BUSTER_WFS_LIMIT)
        {
            c.again = i >= count;
            const WfsRatio r = wfs_ratio(dir, s, c);
            if (r.read)
            {
                const char* name = wfs_name(s, c);
                uint64_t ns[3] = { 0 };
                sum_raw(wfb_text("%s/raw/%s.raw", dir, name), ns);
                const double estimate = wfs_budget_ns(dir, s, c, 0);
                if (llround(r.round_ns * r.rounds) != (long long)ns[2])
                {
                    exit(2);
                }
                fprintf(out, "cell\t%s\t%u\t%s\t%d\t%d\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%.3f\t%.12g\n",
                        s->identity, i, name, r.rounds, wfs_copies(c), ns[0], ns[1], ns[2], estimate, r.ratio);
                t.accepted++;
                t.short_first += r.rounds < BUSTER_WFS_ROUNDS;
                t.retests += c.again;
                t.first += ns[0];
                t.warm += ns[1];
                t.sampled += ns[2];
                t.rounds += r.rounds;
            }
        }
    }
    fprintf(out, "manifest\t%s\t%s\t%s\t%s\t%u\t%d\t%d\t%d\t%d\t%d\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
            s->identity, s->base, s->head, wfs_driver_names[wfs_driver_of(s)], s->corpus_count, result, t.accepted,
            t.short_first, t.retests, t.rounds, t.first, t.warm, t.sampled);
}

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        fputs("usage: reader DIR CELLS.tsv\n", stderr);
        exit(2);
    }
    const char* dir = wfs_plain(argv[1]);
    const WfsSettings s = wfs_settings(dir);
    (void)wfs_corpora(s.only);
    const int status = wfs_print(dir, &s);
    FILE* out = fopen(argv[2], "w");
    if (!out)
    {
        exit(2);
    }
    index_cells(out, dir, &s, status);
    return ferror(out) || fclose(out) || fflush(stdout) ? 2 : status;
}
