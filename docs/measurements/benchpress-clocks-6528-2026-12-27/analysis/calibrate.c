// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Cross-check each control's own clocks against the kernel timeline, observed
// publication, exact receipts, and the budget decision at every cell boundary.
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long Tick;
typedef struct
{
    char name[64];
    unsigned index;
    double budget;
    Tick first, warm, samples, a, b;
} Cell;

typedef struct
{
    Tick request, entry, end, returned;
    unsigned count;
    double verify, reading;
} Turn;

static void check(bool valid, const char* cause)
{
    if (!valid)
    {
        fprintf(stderr, "calibrate: %s\n", cause);
        exit(2);
    }
}

static FILE* input(const char* root, const char* file)
{
    char path[2048];
    const int n = snprintf(path, sizeof(path), "%s/%s", root, file);
    check(n > 0 && n < (int)sizeof(path), "long path");
    FILE* f = fopen(path, "r");
    check(f != NULL, path);
    return f;
}

static int receipts(const char* path, Cell* cells, char* id)
{
    FILE* f = input(path, "base.tsv");
    char line[1024];
    int count = 0, status = 3, total = 0;
    while (fgets(line, sizeof(line), f))
    {
        if (!strncmp(line, "cell\t", 5))
        {
            check(count < 128, "cell count");
            Cell* c = &cells[count++];
            check(sscanf(line, "cell %*s %u %63s %*u %*u %llu %llu %llu %lf", &c->index, c->name, &c->first, &c->warm, &c->samples, &c->budget) == 6, "cell");
        }
        else
        {
            check(sscanf(line, "manifest %16s %*s %*s %*s %*u %d %d", id, &status, &total) == 3, "manifest");
        }
    }
    check(!ferror(f) && !fclose(f) && count == total && count && (status == 0 || status == 1), "control must be whole");
    return count;
}

static void timed_cells(const char* path, Cell* cells, int count, const char* id)
{
    FILE* f = input(path, "clocks.tsv");
    char line[512];
    int i = 0;
    while (fgets(line, sizeof(line), f))
    {
        if (strstr(line, "\tcell\t"))
        {
            char identity[17];
            unsigned index, status;
            check(i < count, "too many clocks");
            Cell* c = &cells[i++];
            check(sscanf(line, "sweep-clock-v1 %16s %*s cell %llu %llu %u %u", identity, &c->a, &c->b, &index, &status) == 5, "cell clock");
            check(!strcmp(identity, id) && c->index == index && !status && c->b - c->a >= c->first + c->warm + c->samples, "cell/receipt");
        }
    }
    check(!ferror(f) && !fclose(f) && i == count, "cell coverage");
}

static void pack(const Cell* cells, int count, int first, int end, const Turn* turn, const char* id, unsigned seq, FILE* out)
{
    double longest = 0;
    for (int i = first; i < end; i++)
    {
        const Cell c = cells[i];
        const Tick duration = c.b - c.a;
        longest = fmax(longest, (double)duration);
        double margin = 0;
        if (i + 1 < count)
        {
            const bool more = i + 1 < end;
            const double b = cells[i + 1].budget > 0 ? cells[i + 1].budget : longest;
            // "more": even at the next cell's start it fit. "end": even immediately
            // after this cell it did not. No per-cell allocation of unobserved cost.
            const Tick decision = more ? cells[i + 1].a : c.b;
            margin = 1e11 - (double)(decision - turn->entry) - b;
            check(more ? margin > 0 : margin <= 0, "decision not determined by clocks");
        }
        fprintf(out, "%s\t%u\t%s\t%llu\t%llu\t%llu\t%llu\t%llu\t%.0f\n", id, seq, c.name, duration, c.first, c.warm,
                c.samples, duration - c.first - c.warm - c.samples, margin);
    }
}

static void join(const char* id, unsigned seq, const Turn* t, Tick origin)
{
    FILE* f = input(".", "holds.tsv");
    char line[1024];
    unsigned matched = 0;
    const double request = (t->request - origin) * 1e-9;
    const double entry = (t->entry - origin) * 1e-9;
    const double end = (t->end - origin) * 1e-9;
    const double post = (t->returned - t->end) * 1e-9;
    while (fgets(line, sizeof(line), f))
    {
        if (!strstr(line, id))
        {
            continue;
        }
        unsigned hold, begun, posted, complete;
        double start, stop, settle, attempt, latest, lower, other;
        char state[20];
        check(sscanf(line, "%u %*s %*s %*s %lf %lf %*s %*s %*s %lf %u %u %u %*s %19s %*s %*s %lf %*s %*s %lf %*s %*s %lf %lf",
                     &hold, &start, &stop, &settle, &begun, &posted, &complete, state, &attempt, &latest, &lower, &other) == 12, "hold fields");
        if (entry >= start && end <= stop)
        {
            check(complete && t->count == begun && t->count == posted && settle > 0, "event coverage");
            check(!strcmp(state, "blocked") || !strcmp(state, "direct"), "unbracketed turn");
            const double upper = fmin(other, latest - fmax(request, attempt));
            const double outer = entry - request + post;
            check(lower <= upper && upper <= outer && settle <= outer - lower, "timeline order");
            printf("%s\t%u\t%u\t%s\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\n",
                   id, seq, hold, state, entry - request, lower, upper, outer - upper, outer - lower, settle, start - request, entry - start, end - entry, post, stop - end);
            matched++;
        }
    }
    check(!ferror(f) && !fclose(f) && matched == 1, "unique turn");
}

int main(int argc, char** argv)
{
    check(argc >= 3, "usage: calibrate ORIGIN_NS DIR...");
    const Tick origin = strtoull(argv[1], NULL, 10);
    FILE* out = fopen("costs.tsv", "w");
    check(out != NULL, "costs");
    fputs("manifest\tturn\tcell\tcell_ns\tfirst_ns\twarm_ns\tsample_ns\tresidual_ns\tmargin_ns\n", out);
    puts("manifest\tturn\thold\tstate\tpre_s\twait_lo\twait_hi\twrapper_lo\twrapper_hi\tsettle_s\tto_owner_s\tto_entry_from_owner_s\tinner_s\treturn_tail_s\tclear_tail_s");
    for (int a = 2; a < argc; a++)
    {
        Cell cells[128] = { 0 };
        char id[17], line[1024];
        const int n = receipts(argv[a], cells, id);
        timed_cells(argv[a], cells, n, id);
        FILE* f = input(argv[a], "turns.tsv");
        int first = 0;
        unsigned turns = 0;
        check(fgets(line, sizeof(line), f) != NULL, "turns");
        while (fgets(line, sizeof(line), f))
        {
            char hash[17];
            Turn t = { 0 };
            unsigned seq, status;
            check(sscanf(line, "%16s %*s %u %llu %llu %llu %llu %*s %*s %*s %*s %lf %*s %lf %u %*s %*s %u",
                         hash, &seq, &t.request, &t.entry, &t.end, &t.returned, &t.verify, &t.reading, &t.count, &status) == 10, "turn");
            check(!strcmp(hash, id) && status == 0 && ++turns == seq && t.count && first + (int)t.count <= n, "control order");
            const int end = first + (int)t.count;
            check(cells[first].a >= t.entry && cells[end - 1].b <= t.end, "turn boundary");
            pack(cells, n, first, end, &t, id, seq, out);
            join(id, seq, &t, origin);
            first = end;
        }
        check(!ferror(f) && !fclose(f) && first == n, "turn coverage");
    }
    return ferror(out) || fclose(out) || fflush(stdout);
}
