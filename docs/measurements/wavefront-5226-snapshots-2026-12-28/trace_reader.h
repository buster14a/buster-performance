// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Offline only. Input IDs are one-based. Durations are invariant TSC ticks.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CAP = 8192, EDGES = 24000 };
typedef uint64_t Tick;
typedef struct
{
    unsigned id;
    unsigned parent;
    unsigned tokens;
    unsigned pass;
    unsigned edge;
    Tick cost;
    Tick sample[5];
    Tick chain;
    Tick end;
} Job;

typedef struct
{
    unsigned to;
    unsigned next;
} Edge;

typedef enum { PREFIX, PARENT, ANY, CURSOR, MIXED, ORACLE } Mode;
static Job jobs[CAP];
static unsigned index_by_id[CAP];
static Edge edges[EDGES];
static unsigned count;
static Tick sum;
static const char* const names[] = {"prefix", "parent", "any", "cursor", "mixed", "oracle"};

static Tick median(unsigned t[5])
{
    for (unsigned i = 1; i < 5; i++)
    {
        unsigned v = t[i];
        unsigned j = i;
        while (j && t[j - 1] > v)
        {
            t[j] = t[j - 1];
            j--;
        }
        t[j] = v;
    }
    return t[2];
}

static void load(const char* label, const char* path, const char* refs)
{
    FILE* f = fopen(path, "r");
    char line[512];
    char name[32];
    assert(f && fgets(line, sizeof line, f));
    memset(index_by_id, 0, sizeof index_by_id);
    count = 0;
    sum = 0;
    Tick largest = 0;
    Tick chain = 0;
    unsigned roots = 0;
    unsigned lazy = 0;
    unsigned max_id = 0;
    while (fgets(line, sizeof line, f))
    {
        unsigned id, parent, tokens, pass, params, t[5];
        int n = sscanf(line, "%31s%u%u%u%u%*u%u%u%u%u%u%u", name, &id, &parent, &tokens,
                       &pass, &params, t, t+1, t+2, t+3, t+4);
        assert(n == 11);
        if (!strcmp(label, name))
        {
            assert(id && id < CAP && !index_by_id[id] && parent < CAP && count + 1 < CAP);
            unsigned p = index_by_id[parent];
            assert(!parent || p);
            for (unsigned r = 0; r < 5; r++) jobs[count+1].sample[r] = t[r];
            Tick cost = median(t);
            assert(cost);
            index_by_id[id] = ++count;
            Job* j = jobs + count;
            j->id = id;
            j->parent = p;
            j->tokens = tokens;
            j->pass = pass;
            j->cost = cost;
            j->chain = jobs[p].chain + cost;
            j->edge = 0;
            roots += !parent;
            lazy += params;
            sum += cost;
            if (cost > largest) largest = cost;
            if (chain < jobs[count].chain) chain = jobs[count].chain;
            if (max_id < id) max_id = id;
        }
    }
    assert(feof(f) && count);
    fclose(f);
    f = fopen(refs, "r");
    assert(f && fgets(line, sizeof line, f));
    unsigned e = 0;
    while (fgets(line, sizeof line, f))
    {
        unsigned a, b;
        assert(sscanf(line, "%31s%u%u", name, &a, &b) == 3);
        if (!strcmp(name, label))
        {
            assert(a < CAP && b < CAP && index_by_id[a] && index_by_id[b] && e + 1 < EDGES);
            Job* j = jobs + index_by_id[a];
            edges[++e] = (Edge){.to = index_by_id[b], .next = j->edge};
            j->edge = e;
        }
    }
    assert(feof(f) && e);
    fclose(f);
    // Reconstruct from roots and actual edge sets. Ignore speculative completion here.
    unsigned char named[CAP] = {0};
    for (unsigned j = 1; j <= count; j++) named[j] = !jobs[j].parent;
    unsigned published = 0;
    for (unsigned pass = 1; published < count; pass++)
    {
        unsigned before = published;
        for (unsigned id = max_id; id; id--)
        {
            unsigned j = index_by_id[id];
            if (j > published && named[j])
            {
                published++;
                assert(j == published && jobs[j].pass == pass);
                for (unsigned k = jobs[j].edge; k; k = edges[k].next) named[edges[k].to] = 1;
            }
        }
        assert(before != published);
    }
    fprintf(stderr, "%s jobs=%u roots=%u passes=%u lazy=%u edges=%u ticks=%llu max=%llu chain=%llu serial-order=verified\n",
            label, count, roots, jobs[count].pass, lazy, e, (unsigned long long)sum,
            (unsigned long long)largest, (unsigned long long)chain);
}
