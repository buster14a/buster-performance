// The spine against the lanes, by the census's stretches (buster#3703): an estimate, not a measurement. Each stretch of
// text with tokens (census's stretches.tsv, in the order the front met them) is preceded by the spine's work since the
// last one (directives, skipped bytes, files pushed) and is a lane's work (its stream tokens). Consecutive stretches
// make a task once they hold TARGET bytes; a task is ready when the spine has passed its last stretch. The spine reads
// in order on its own core and takes tasks once it is done; the other LANES - 1 take ready tasks in order. Costs are
// cycles: a directive, a skipped byte, a file pushed, a stream token, and the lanes' slowdown at LANES (the page's
// 1.27 at eight).
//
//   spine_sim STRETCHES TAG TARGET LANES DIRECTIVE SKIPPED PUSH TOKEN SLOWDOWN
//
// Prints the spine's own time, the lanes' work over LANES, and when the last task ends (M cycles).
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv)
{
    if (argc != 10)
    {
        fprintf(stderr, "usage: spine_sim STRETCHES TAG TARGET LANES DIRECTIVE SKIPPED PUSH TOKEN SLOWDOWN\n");
        return 2;
    }
    FILE* const in = fopen(argv[1], "r");
    const char* const tag = argv[2];
    const double target = atof(argv[3]);
    const uint32_t lanes = (uint32_t)atoi(argv[4]);
    const double c_directive = atof(argv[5]);
    const double c_skipped = atof(argv[6]);
    const double c_push = atof(argv[7]);
    const double c_token = atof(argv[8]) * atof(argv[9]);
    if (in == NULL || lanes == 0 || lanes > 64)
    {
        fprintf(stderr, "spine_sim: bad arguments\n");
        return 2;
    }
    // Tasks: when each is ready (the spine's time at its last stretch) and its work.
    double* ready = NULL;
    double* work = NULL;
    uint32_t count = 0;
    uint32_t cap = 0;
    double spine = 0.0;
    double task_bytes = 0.0;
    double task_work = 0.0;
    double total_work = 0.0;
    char* line = NULL;
    size_t line_cap = 0;
    bool header = true;
    while (getline(&line, &line_cap, in) > 0)
    {
        char t[64] = "";
        char path[4096];
        char cls[32];
        unsigned long long start, bytes, raw, stream, directives, lines, skipped, pushes;
        if (header)
        {
            header = false;
            continue;
        }
        if (sscanf(line, "%63[^\t]\t%4095[^\t]\t%31[^\t]\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu", t, path, cls, &start, &bytes, &raw, &stream, &directives,
                   &lines, &skipped, &pushes) != 11 || strcmp(t, tag) != 0)
        {
            continue;
        }
        spine += (double)directives * c_directive + (double)skipped * c_skipped + (double)pushes * c_push;
        task_bytes += (double)bytes;
        task_work += (double)stream * c_token;
        if (task_bytes >= target)
        {
            if (count == cap)
            {
                cap = cap == 0 ? 1024u : cap * 2u;
                ready = realloc(ready, cap * sizeof(double));
                work = realloc(work, cap * sizeof(double));
            }
            ready[count] = spine;
            work[count] = task_work;
            count += 1u;
            total_work += task_work;
            task_bytes = 0.0;
            task_work = 0.0;
        }
    }
    if (task_work > 0.0)
    {
        if (count == cap)
        {
            cap += 1u;
            ready = realloc(ready, cap * sizeof(double));
            work = realloc(work, cap * sizeof(double));
        }
        ready[count] = spine;
        work[count] = task_work;
        count += 1u;
        total_work += task_work;
    }
    // Lane 0 is the spine: free once its reading is done. The others are free from the start.
    double free_at[64];
    for (uint32_t l = 0; l < lanes; l += 1)
    {
        free_at[l] = l == 0 ? spine : 0.0;
    }
    double end = spine;
    double idle = 0.0;
    for (uint32_t i = 0; i < count; i += 1)
    {
        uint32_t best = 0;
        for (uint32_t l = 1; l < lanes; l += 1)
        {
            best = free_at[l] < free_at[best] ? l : best;
        }
        const double begin = free_at[best] > ready[i] ? free_at[best] : ready[i];
        idle += begin - free_at[best];
        free_at[best] = begin + work[i];
        end = free_at[best] > end ? free_at[best] : end;
    }
    printf("%s target %.0f lanes %u: tasks %u; spine %.2f M; lanes' work %.2f M, over %u lanes %.2f M; the last task ends at %.2f M; lanes idle waiting %.2f M\n", tag,
           target, lanes, count, spine / 1e6, total_work / 1e6, lanes, total_work / 1e6 / lanes, end / 1e6, idle / 1e6);
    free(line);
    free(ready);
    free(work);
    fclose(in);
    return 0;
}
