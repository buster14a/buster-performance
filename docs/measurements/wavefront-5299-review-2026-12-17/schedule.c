// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Offline replay of the bounded unity.tsv fixture. Cost is in TSC ticks, not CPU cycles.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct Job
{
    unsigned id;
    unsigned parent;
    unsigned tokens;
    unsigned depth;
    uint64_t ticks;
    uint64_t chain;
    uint64_t start;
    uint64_t end;
} Job;

static Job jobs[8192];
static unsigned ids[65536];
static unsigned n;

static uint64_t simulate(unsigned cores, unsigned mode)
{
    uint64_t now = 0;
    unsigned prefix = 0;
    unsigned completed = 0;
    for (unsigned j = 1; j <= n; j++)
    {
        jobs[j].start = 0;
        jobs[j].end = 0;
    }
    while (completed < n)
    {
        while (prefix < n && jobs[prefix + 1].end && jobs[prefix + 1].end <= now)
        {
            prefix++;
        }
        unsigned busy = 0;
        uint64_t next = UINT64_MAX;
        completed = 0;
        for (unsigned j = 1; j <= n; j++)
        {
            if (jobs[j].end > now)
            {
                busy++;
                if (jobs[j].end < next) next = jobs[j].end;
            }
            else if (jobs[j].end) completed++;
        }
        unsigned oldest = prefix + 1;
        while (oldest <= n && jobs[oldest].end) oldest++;
        while (busy < cores && completed + busy < n)
        {
            unsigned best = 0;
            for (unsigned j = 1; j <= n; j++)
            {
                const unsigned p = jobs[j].parent;
                const int done = p == 0 || (jobs[p].end && jobs[p].end <= now);
                const int ready = mode == 1 ? done : (mode == 2 ? 1 : p <= prefix);
                if (ready && !jobs[j].end && (mode == 3 || (mode == 4 && j == oldest)))
                {
                    best = j;
                    break;
                }
                if (ready && !jobs[j].end && (!best || jobs[j].tokens > jobs[best].tokens)) best = j;
            }
            if (!best) break;
            jobs[best].start = now;
            jobs[best].end = now + jobs[best].ticks;
            if (jobs[best].end < next) next = jobs[best].end;
            busy++;
        }
        if (completed < n)
        {
            assert(next > now && next < UINT64_MAX);
            now = next;
        }
    }
    return now;
}

static void report(const char* name)
{
    unsigned roots = 0;
    unsigned depth = 0;
    unsigned long long largest = 0;
    unsigned long long serial = 0;
    unsigned long long root_cost = 0;
    unsigned top = 0;
    for (unsigned i = 1; i <= n; i++)
    {
        const Job j = jobs[i];
        serial += j.ticks;
        if (!j.parent)
        {
            roots++;
            root_cost += j.ticks;
        }
        if (j.ticks > largest) largest = j.ticks;
        if (j.chain > jobs[top].chain) top = i;
        if (j.depth > depth) depth = j.depth;
    }
    printf("%s jobs=%u roots=%u root_ticks=%llu sum=%llu max=%llu chain=%llu depth=%u\n",
           name, n, roots, root_cost, serial, largest, (unsigned long long)jobs[top].chain, depth);
    printf("heaviest chain, leaf first (id:ticks)");
    for (unsigned j = top; j; j = jobs[j].parent)
    {
        printf(" %u:%llu", jobs[j].id, (unsigned long long)jobs[j].ticks);
    }
    puts("");
    for (unsigned cores = 1; cores <= 8; cores *= 2)
    {
        printf("%u workers", cores);
        for (unsigned mode = 0; mode <= 4; mode++)
        {
            unsigned long long elapsed = simulate(cores, mode);
            printf("  %llu (%.3fx)", elapsed, (double)serial / elapsed);
        }
        puts("");
    }
}

int main(void)
{
    char line[256];
    char current[24] = {0};
    assert(fgets(line, sizeof(line), stdin));
    while (fgets(line, sizeof(line), stdin))
    {
        char name[24];
        unsigned id, parent, tokens, pass;
        unsigned long long t[5];
        int fields = sscanf(line, "%23s %u %u %u %u %llu %llu %llu %llu %llu",
                            name, &id, &parent, &tokens, &pass, t, t+1, t+2, t+3, t+4);
        assert(fields == 10 && id && id < 65536 && parent < 65536 && tokens && pass);
        if (strcmp(current, name))
        {
            if (n) report(current);
            n = 0;
            memset(ids, 0, sizeof(ids));
            strcpy(current, name);
        }
        for (unsigned i = 1; i < 5; i++)
        {
            for (unsigned j = i; j && t[j] < t[j-1]; j--)
            {
                unsigned long long tmp = t[j];
                t[j] = t[j-1];
                t[j-1] = tmp;
            }
        }
        assert(!ids[id] && (!parent || ids[parent]) && n < 8191 && t[0]);
        ids[id] = ++n;
        jobs[n] = (Job){
            .id = id,
            .parent = ids[parent],
            .tokens = tokens,
            .depth = jobs[ids[parent]].depth + 1,
            .ticks = t[2],
            .chain = jobs[ids[parent]].chain + t[2],
        };
    }
    if (n) report(current);
    return 0;
}
