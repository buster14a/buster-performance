// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Separate admission from machine contention. Charge only witnessed overlap.
// Use the primary reader once, never an additional request for a second witness.
#define main metrics_main
#include "metrics.c"
#undef main

typedef struct
{
    char id[17], state[16], type;
    int serial;
    double first, latest_grant, last, last_wait, lo, hi;
} Attempt;

static Attempt qin[BUSTER_LIMIT];
static int n;

static bool control(const Attempt* a)
{
    return !strcmp(a->id, "64037b9b36656297") || !strcmp(a->id, "8d50b450355d9906");
}

static void read_class(void)
{
    char line[1024];
    FILE* f = fopen("requests.tsv", "r");
    check(f && fgets(line, sizeof(line), f));
    while (fgets(line, sizeof(line), f))
    {
        if (line[0] == 'P' && line[2] != 'M')
        {
            check(n < BUSTER_LIMIT);
            Attempt* a = qin + n++;
            check(sscanf(line, "P %c %16s %d %15s %*u %*u %*s %lf %*s %lf %lf %*s %lf %lf %*s %*s %lf",
                         &a->type, a->id, &a->serial, a->state, &a->first, &a->latest_grant,
                         &a->last, &a->lo, &a->hi, &a->last_wait) == 10);
            check(strchr("ABCDE", a->type) && fabs(a->lo - fmax(0, a->last_wait - a->first)) < 1e-6);
        }
    }
    check(!ferror(f) && !fclose(f));
}

static void charge_class(const Attempt* a)
{
    double controls = 0, same = 0, busy = 0, machine = 0;
    for (int i = 0; i < n; i++)
    {
        const Attempt* b = qin + i;
        if (b != a && b->type == a->type && b->latest_grant >= 0)
        {
            // The grant was observed by latest_grant. It was still held at last.
            const double seconds = overlap(a->first, a->last_wait, b->latest_grant, b->last);
            controls += control(b) ? seconds : 0;
            same += strcmp(a->id, "-") && !strcmp(b->id, a->id) ? seconds : 0;
            busy += seconds;
        }
    }
    for (int i = 0; i < count; i++)
    {
        if (selected(h + i, 'O'))
        {
            machine += overlap(a->first, a->last_wait, h[i].start, h[i].end);
        }
    }
    check(busy <= a->lo + 1e-6 && machine <= a->lo + 1e-6);
    printf("%c\t%s\t%d\t%s\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n", a->type, a->id, a->serial,
           a->state, a->lo, a->hi, busy, controls, same, machine);
}

int main(void)
{
    load();
    read_class();
    puts("class\tmanifest\tserial\tstate\twait_lo\twait_hi\tclass_busy_s\tcontrol_class_s\tsame_manifest_s\tcontrol_machine_s");
    for (int i = 0; i < n; i++)
    {
        charge_class(qin + i);
    }
    return fflush(stdout) ? 2 : 0;
}
