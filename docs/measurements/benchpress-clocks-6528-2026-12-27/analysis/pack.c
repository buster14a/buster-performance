// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Reconstruct cell times only for manifests with matching, uninterrupted log/receipt order.
// Input: reader.c's cell index and archive_log.c's log. Result: observed and predicted turn ends.
// Predictions (seconds) from wfs_budget_ns, never the future measured duration of a cell.
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    char name[64];
    double measured;
    double raw, less;
    double estimate;
    bool end;
} Cell;

typedef struct
{
    char id[17], driver[16];
    unsigned count, corpora, turns, over, waits;
    double admit, total, checking, reading, max, residual;
    double model, ab, ba, min_slack;
    Cell cells[128];
} Run;

static void check(bool valid)
{
    if (!valid)
    {
        fputs("pack: inconsistent data\n", stderr);
        exit(2);
    }
}

#include "profile.h"

static FILE* input(const char* root, const char* name)
{
    char path[4096];
    const int n = snprintf(path, sizeof(path), "%s/%s", root, name);
    check(n > 0 && n < (int)sizeof(path));
    FILE* f = fopen(path, "r");
    check(f != NULL);
    return f;
}

static bool index_run(Run* run, const char* root)
{
    FILE* f = input(root, "base.tsv");
    char line[1024];
    int result = -1;
    unsigned recorded = 0;
    while (fgets(line, sizeof(line), f))
    {
        if (!strncmp(line, "manifest\t", 9))
        {
            check(sscanf(line, "manifest %16s %*s %*s %15s %u %d %u", run->id, run->driver, &run->corpora, &result, &recorded) == 5);
        }
        else
        {
            check(run->count < 128);
            Cell* cell = &run->cells[run->count++];
            uint64_t first, warm, samples;
            check(sscanf(line, "cell %*s %*u %63s %*d %*d %" SCNu64 " %" SCNu64 " %" SCNu64 " %lf",
                         cell->name, &first, &warm, &samples, &cell->estimate) == 5);
            cell->raw = cell->measured = (double)(first + warm + samples) * 1e-9;
            cell->estimate *= 1e-9;
        }
    }
    check(!ferror(f) && !fclose(f) && recorded == run->count && (result == 0 || result == 1 || result == 3));
    return result != 3;
}

// For the shadow, preserve every raw nanosecond and remove only the loader
// delta from a turn's residual. Split the remainder as for the baseline.
// In clocked controls use the exact per-cell time instead in both arms.
static void turns(Run* run, const char* root, bool shadow)
{
    FILE* f = input(root, "log.tsv");
    char line[512], name[64];
    unsigned first = 0, next = 0, ended = 0, starts = 0;
    while (fgets(line, sizeof(line), f))
    {
        unsigned held, timing, cells, checking, reading, admit;
        if (sscanf(line, "admit %u", &admit) == 1)
        {
            starts++;
            run->admit = admit * 0.01;
        }
        else if (sscanf(line, "cell %63s", name) == 1)
        {
            check(next < run->count && !strcmp(name, run->cells[next].name));
            next++;
        }
        else if (sscanf(line, "hold %u %u %u %u %u", &held, &timing, &cells, &checking, &reading) == 5)
        {
            check(cells > 0 && next == first + cells);
            double missing = timing * 0.01;
            double cost = 0;
            for (unsigned i = first; i < next; i++)
            {
                missing -= run->cells[i].measured;
                if (shadow)
                {
                    const Charge d = saving(run->cells[i].name);
                    cost += d.mean * 1e-9;
                    run->ab += d.ab * 1e-9;
                    run->ba += d.ba * 1e-9;
                }
            }
            check(missing >= -0.005 && (!shadow || missing >= cost));
            const double slack = missing - cost;
            run->min_slack = !run->turns || slack < run->min_slack ? slack : run->min_slack;
            run->model += cost;
            for (unsigned i = first; i < next; i++)
            {
                run->cells[i].measured += missing / cells;
                run->cells[i].less = run->cells[i].raw + slack / cells;
            }
            run->residual += missing;
            run->turns++;
            run->total += held * 0.01;
            run->max = run->max < held * 0.01 ? held * 0.01 : run->max;
            run->checking += checking * 0.01;
            run->reading += reading * 0.01;
            run->over += held > 12000;
            run->cells[next - 1].end = true;
            first = next;
        }
        else if (!strcmp(line, "wait\n"))
        {
            run->waits++;
        }
        else
        {
            check(!strcmp(line, "done\n"));
            ended++;
        }
    }
    check(!ferror(f) && !fclose(f) && starts == 1 && ended == 1 && first == run->count && run->turns > 0);
}

static void exact(Run* run)
{
    FILE* f = input(".", "costs.tsv");
    char line[512], id[32], name[64];
    unsigned n = 0;
    check(fgets(line, sizeof(line), f) != NULL);
    while (fgets(line, sizeof(line), f))
    {
        double ns, residual;
        check(sscanf(line, "%31s %*u %63s %lf %*s %*s %*s %lf", id, name, &ns, &residual) == 4);
        if (!strcmp(id, run->id))
        {
            check(n < run->count);
            Cell* cell = &run->cells[n++];
            const Charge d = saving(name);
            check(!strcmp(name, cell->name) && residual >= d.mean);
            cell->measured = ns * 1e-9;
            cell->less = (ns - d.mean) * 1e-9;
            check(cell->less >= cell->raw);
        }
    }
    check(n == run->count && !ferror(f) && !fclose(f));
}

static void replay(Run* run, bool model)
{
    unsigned count = 0, over = 0, mismatch = 0;
    double longest = 0.0, used = 0.0, peak = 0.0;
    const double mean = (run->checking + run->reading) / run->turns;
    for (unsigned i = 0; i < run->count; i++)
    {
        const Cell c = run->cells[i];
        const double duration = model ? c.less : c.measured;
        used = (longest ? used : mean) + duration;
        longest = longest > duration ? longest : duration;
        const double estimate = i + 1 < run->count ? run->cells[i + 1].estimate : 0;
        const bool end = i + 1 == run->count || used + (estimate > 0 ? estimate : longest) >= 100.0;
        mismatch += end != c.end;
        if (end)
        {
            count++;
            over += used > 120.0;
            peak = peak > used ? peak : used;
            longest = 0;
        }
    }
    if (model)
    {
        printf("\t%.6f\t%.6f\t%.6f\t%.6f", run->model, run->ab, run->ba, run->min_slack);
    }
    else
    {
        printf("%s\t%s\t%u\t%u\t%.2f\t%u\t%u\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%u",
               run->id, run->driver, run->corpora, run->count, run->admit, run->waits, run->turns, run->total, run->checking,
               run->reading, run->residual, run->max, run->over);
    }
    printf("\t%u\t%.2f\t%u\t%u", count, peak, over, mismatch);
}

int main(int argc, char** argv)
{
    const bool clocked = argc >= 2 && !strcmp(argv[1], "--exact");
    const bool shadow = clocked || (argc >= 2 && !strcmp(argv[1], "--shadow"));
    printf("manifest\tdriver\tcorpora\tcells\tadmit_s\twait_messages\tturns\theld_s\tverify_s\tread_s\tcell_residual_s\tmax_s\tgt120\treplay_turns\treplay_max_s\treplay_gt120\tboundary_differences");
    if (shadow)
    {
        read_profile("profile.tsv");
        printf("\tprojected_s\tAB_s\tBA_s\tmin_residual_left_s\tshadow_turns\tshadow_max_s\tshadow_gt120\tshadow_boundary_differences");
    }
    putchar('\n');
    for (int i = shadow ? 2 : 1; i < argc; i++)
    {
        Run r = { 0 };
        if (index_run(&r, argv[i]))
        {
            turns(&r, argv[i], shadow);
            if (clocked)
            {
                exact(&r);
            }
            replay(&r, false);
            if (shadow)
            {
                replay(&r, true);
            }
            putchar('\n');
        }
        else
        {
            fprintf(stderr, "%s incomplete, excluded\n", r.id);
        }
    }
    return fflush(stdout) ? 2 : 0;
}
