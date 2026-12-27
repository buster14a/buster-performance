// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Collector health at the last heartbeat in each saved stream.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef long long Tick;
static Tick base;

static void check(bool valid)
{
    if (!valid)
    {
        fputs("health: bad or nonmonotone collector heartbeat\n", stderr);
        exit(2);
    }
}

static void stream(const char* name)
{
    char line[8192];
    FILE* f = fopen(name, "r");
    check(f != NULL);
    Tick origin = 0, cpu = 0, last = 0, gap = 0, bracket = 0, scans = 0, changed = 0, beats = 0;
    while (fgets(line, sizeof(line), f))
    {
        Tick t, v, t2, a, b;
        if (sscanf(line, "0 origin %lld", &v) == 1)
        {
            check(!origin);
            origin = v;
            if (!base)
            {
                base = origin;
            }
        }
        else if (sscanf(line, "%lld time %*s %lld %lld %lld %lld", &t, &t2, &a, &b, &v) == 5)
        {
            check(t2 >= t && t > last && a >= scans && b >= changed && v >= cpu);
            if (t2 - t > bracket)
            {
                bracket = t2 - t;
            }
            if (t - last > gap)
            {
                gap = t - last;
            }
            last = t;
            cpu = v;
            scans = a;
            changed = b;
            beats++;
        }
        else if (sscanf(line, "%lld cpu %lld", &t, &v) == 2)
        {
            check(t > last && v >= cpu);
            if (last && t - last > gap)
            {
                gap = t - last;
            }
            if (!origin)
            {
                origin = t;
            }
            cpu = v;
            last = t;
            beats++;
        }
    }
    check(!ferror(f) && !fclose(f) && beats && cpu && base && origin);
    const bool activity = !strcmp(name, "activity.log");
    printf("%s\t%.6f\t%.6f\t%lld\t%lld\t%lld\t%.6f\t%lld\t%.9f\n", name, (origin - base) * 1e-9,
           ((activity ? last : origin + last) - base) * 1e-9, beats, scans, changed, gap * 1e-9, bracket, cpu * 1e-9);
}

int main(void)
{
    puts("reader\torigin_or_first_beat_s\tlast_beat_s\tbeats\tscans\trecorded_changes\tmax_gap_s\tmax_anchor_bracket_ns\tcpu_s");
    stream("trace");
    stream("extra");
    stream("edges");
    stream("activity.log");
    return fflush(stdout) ? 2 : 0;
}
