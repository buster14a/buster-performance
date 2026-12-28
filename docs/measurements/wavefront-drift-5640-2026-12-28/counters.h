// Production perf stat. Keep user events, kernel events and the separate
// warm driver apart. Event counts are integers.
#pragma once
#include "common.h"

typedef enum SourceKind
{
    HEADER,
    ENUM,
    SKIP,
    ELF,
    EARLY
} SourceKind;

static int compare_counts(const void* a, const void* b)
{
    long long x = *(const long long*)a;
    long long y = *(const long long*)b;
    return (x > y) - (x < y);
}

static void cold_events(FILE* out, const char* unit, SourceKind kind, const Profile* warm)
{
    static const char* const events[] = { "cycles:u", "instructions:u", "branch-misses:u", "cycles:k" };
    static const char* const pins[] = { "c03ccb0", "c03ccb0", "dd18efe", "4498425", "c4a534a" };
    static const char* const labels[] = { "hdr", "enum", "skip", "elf", "early" };
    static const int rows[] = { 3, 11, 1, 1, 1 };
    const char* name = unit;
    char path[256];
    switch (kind)
    {
        case HEADER:
            snprintf(path, sizeof(path), "../wavefront-5825-remove-hdr-cache-2026-12-22/raw/%s-counts.csv", unit);
            break;
        case ENUM:
            strcpy(path, "../wavefront-file-scope-ledger-2026-12-22/enum-ab-9700x/stat.txt");
            break;
        case SKIP:
            strcpy(path, "../wavefront-skip-carries-2026-12-26/counters/base-core.log");
            break;
        case ELF:
            snprintf(path, sizeof(path), "../wavefront-5238-elf-tables-2026-12-27/stock/%s.stat", unit);
            break;
        case EARLY:
            if (!strcmp(unit, "sqlite3"))
            {
                name = "sqlite";
            }
            else if (!strcmp(unit, "lua33") || !strcmp(unit, "musl1336"))
            {
                name = unit[0] == 'l' ? "lua" : "musl";
            }
            snprintf(path, sizeof(path), "../wavefront-4961-ceiling-review-2026-12-17/cold/perfstat_strace_%s.txt",
                    !strcmp(name, "sqlite") || !strcmp(name, "raddbg") ? "sqlite_raddbg" : "lua_musl_radbin_lnk_shell");
            break;
    }
    int rev = revision(pins[kind]);
    FILE* f = source(path);
    char buf[512], project[32], tag[32];
    int n[4] = { 0 };
    long long values[4][11];
    bool active = kind != SKIP && kind != EARLY;
    double task_ms = 0, elapsed = 0;
    while (line(f, buf))
    {
        long long value;
        if (kind == EARLY)
        {
            if (sscanf(buf, "=== %31[^:]", project) == 1)
            {
                active = !strcmp(project, name) && strstr(buf, "perf stat (15 runs,");
                continue;
            }
            if (!active)
            {
                continue;
            }
            if (strstr(buf, "msec task-clock"))
            {
                BUSTER_CHECK(sscanf(buf, "%lf", &task_ms) == 1);
                continue;
            }
            if (strstr(buf, "seconds time elapsed"))
            {
                BUSTER_CHECK(sscanf(buf, "%lf", &elapsed) == 1);
                continue;
            }
            BUSTER_CHECK(sscanf(buf, "%lld %31s", &value, tag) == 2);
        }
        else if (kind == ENUM)
        {
            if (sscanf(buf, "%31s base %31s %lld", project, tag, &value) != 3 || strcmp(project, unit))
            {
                continue;
            }
        }
        else
        {
            if (kind == SKIP && sscanf(buf, "inputs of %31[^:]", project) == 1)
            {
                active = !strcmp(project, unit);
                continue;
            }
            if (!active || !strstr(buf, ",,") || (kind == HEADER && strncmp(buf, "base r", 6)))
            {
                continue;
            }
            const char* start = kind == HEADER ? buf + 8 : buf;
            double running;
            BUSTER_CHECK(sscanf(start, "%lld,,%31[^,],%*[^,],%*d,%lf", &value, tag, &running) == 3 && running == 100);
        }
        for (int j = 0; j < 4; j += 1)
        {
            if (!strcmp(tag, events[j]))
            {
                BUSTER_CHECK(n[j] < rows[kind] && value > 0);
                if (kind == HEADER)
                {
                    BUSTER_CHECK(buf[6] == '1' + n[j]);
                }
                values[j][n[j]++] = value;
            }
        }
    }
    fclose(f);
    fprintf(out, "%s\t%.9s\t%s\t%d", labels[kind], history[rev].id, unit, rows[kind]);
    double counts[4] = { 0 };
    for (int j = 0; j < 4; j += 1)
    {
        if ((kind == HEADER && j == 3) || (kind == EARLY && j == 2))
        {
            fputs("\tNA", out);
        }
        else
        {
            BUSTER_CHECK(n[j] == rows[kind]);
            qsort(values[j], n[j], sizeof(long long), compare_counts);
            counts[j] = values[j][n[j] / 2];
            fprintf(out, "\t%.0f", counts[j]);
        }
    }
    fprintf(out, "\t%.5f", counts[1] / counts[0]);
    if (warm)
    {
        BUSTER_CHECK(warm->rev == rev && !strcmp(unit, warm->unit));
        int t = warm->tokens;
        fprintf(out, "\t%d\t%d\t%.6f\t%.6f\t", warm->index, t, counts[0] / t, counts[1] / t);
        if (kind == EARLY)
        {
            fputs("NA", out);
        }
        else
        {
            fprintf(out, "%.8f", counts[2] / t);
        }
        fprintf(out, "\t%.6f\t%+.6f", counts[3] / t, (counts[0] - 1e6 * warm->data[TOTAL].cy) / t);
    }
    else
    {
        fputs("\tNA\tNA\tNA\tNA\tNA\tNA\tNA", out);
    }
    if (kind == EARLY)
    {
        BUSTER_CHECK(task_ms > 0 && elapsed > 0);
        fprintf(out, "\t%.2f\t%.6f\t%.5f\n", task_ms, elapsed * 1e3, (counts[0] + counts[3]) / (1e6 * task_ms));
    }
    else
    {
        fputs("\tNA\tNA\tNA\n", out);
    }
}

static FILE* cold_counters(void)
{
    FILE* out = open_file("build/counters.tsv", "w");
    fputs("source\tbase\tcorpus\trows_per_event\tcycles_u\tinstructions_u\tbmiss_u\tcycles_k\tIPC\twarm_row\tT\tuser_T\tins_T\tbmiss_T\tkernel_T\tuser_minus_warm_ref_T\ttask_ms\telapsed_ms\teffective_GHz\n", out);
    const char* const units[] = { "sqlite3", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk" };
    for (size_t u = 0; u < BUSTER_COUNT(units); u += 1)
    {
        cold_events(out, units[u], HEADER, NULL);
        if (u == 1 || u == 2)
        {
            cold_events(out, units[u], EARLY, NULL);
        }
        if (u > 0 && u < 4)
        {
            cold_events(out, units[u], SKIP, NULL);
        }
        if (u == 4 || u == 5)
        {
            cold_events(out, units[u], ENUM, NULL);
        }
    }
    return out;
}
