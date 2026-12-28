// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Necessary conditions on any schedule under the recorded-duration model.
// No engine or machine timing. Ordinals in this file are used for proofs.
#include "trace_reader.h"
#include <stdbool.h>
#include <inttypes.h>

typedef enum { COMMITTED, COMPLETION, KNOWN } Release;
static const char* const policy_names[] = {"committed","hint","known"};
static Tick start[CAP], finish[CAP], previous_bound[CAP];
static Tick minimum(Tick a, Tick b) { return a < b ? a : b; }
static Tick maximum(Tick a, Tick b) { return a > b ? a : b; }
static Tick ceiling(Tick a, unsigned w) { return (a+w-1)/w; }

// A job can be predicted on *any* recorded caller's completion. For this
// optimistic relaxation there are unlimited workers and no queue costs.
// Nonnegative job durations make multi-source Dijkstra applicable to cycles.
static void shortest(void)
{
    bool seen[CAP] = {false};
    for (unsigned i = 1; i <= count; i++) start[i] = jobs[i].parent ? UINT64_MAX : 0;
    for (unsigned n = 0; n < count; n++)
    {
        unsigned next = 0;
        for (unsigned i = 1; i <= count; i++)
            if (!seen[i] && (!next || start[i] < start[next])) next = i;
        assert(next && start[next] != UINT64_MAX);
        seen[next] = true;
        Tick at = start[next]+jobs[next].cost;
        for (unsigned k = jobs[next].edge; k; k = edges[k].next)
        {
            unsigned to = edges[k].to;
            if (at < start[to]) { assert(!seen[to]); start[to] = at; }
        }
    }
}

typedef struct
{
    Tick* heap;
    unsigned n;
    Tick left, longest;
} Unstarted;

// Give away K-1 entire largest jobs at every frontier, independently.
// The remaining jobs still need all their work and their largest duration.
static void append(Unstarted* u, Tick c, unsigned cap)
{
    if (u->n < cap)
    {
        unsigned i = ++u->n;
        while (i > 1 && c < u->heap[i/2])
        {
            u->heap[i] = u->heap[i/2];
            i /= 2;
        }
        u->heap[i] = c;
    }
    else
    {
        Tick must = c;
        if (cap && c > u->heap[1])
        {
            must = u->heap[1];
            unsigned i = 1;
            while (2*i <= u->n)
            {
                unsigned k = 2*i;
                if (k+1 <= u->n && u->heap[k+1] < u->heap[k]) k++;
                if (u->heap[k] >= c) break;
                u->heap[i] = u->heap[k];
                i = k;
            }
            u->heap[i] = c;
        }
        u->left += must;
        u->longest = maximum(u->longest,must);
    }
}

static Tick bound(Release mode, unsigned width, unsigned slots, Tick service)
{
    assert(width && slots);
    unsigned sorted[CAP] = {0};
    Unstarted* cuts = NULL;
    Tick* heap = NULL;
    if (slots < count)
    {
        cuts = calloc(count+1,sizeof(*cuts));
        heap = calloc((count+1)*slots,sizeof(*heap));
        assert(cuts && heap);
        for (unsigned i = 1; i < count; ++i) cuts[i].heap = heap+(size_t)i*slots;
    }
    if (mode == COMPLETION) shortest();
    finish[0] = 0;
    for (unsigned j = 1; j <= count; j++)
    {
        if (mode != COMPLETION) start[j] = mode == KNOWN ? 0 : finish[jobs[j].parent];
        Tick done = maximum(finish[j-1],start[j]+jobs[j].cost);
        // All jobs 1..j must have finished before j's publication starts.
        // For each release time t, count the work unable to start before t.
        unsigned pos = j;
        while (pos > 1 && start[sorted[pos-1]] < start[j])
        {
            sorted[pos] = sorted[pos-1];
            --pos;
        }
        sorted[pos] = j;
        Tick work = 0;
        for (unsigned k = 1; k <= j; k++)
        {
            unsigned id = sorted[k];
            work += jobs[id].cost;
            done = maximum(done,start[id]+ceiling(work,width));
        }
        if (cuts)
        {
            for (unsigned i = 1; i < j; i++)
            {
                append(&cuts[i],jobs[j].cost,slots-1);
                Tick remaining = maximum(cuts[i].longest,ceiling(cuts[i].left,width));
                done = maximum(done,finish[i]+remaining);
            }
        }
        finish[j] = done+service;
    }
    free(heap);
    free(cuts);
    assert(finish[count] >= ceiling(sum,width));
    assert(finish[count] >= count*service);
    assert(finish[count] <= sum+count*service);
    if (slots == 1) assert(finish[count] == sum+count*service);
    return finish[count];
}

static void evaluate(unsigned input, const char* label, unsigned width, unsigned ns, unsigned slots)
{
    const double cold[] = {34.573,9.745,12.221};
    Tick service = ns*38/10;
    Tick last = UINT64_MAX;
    for (Release m = COMMITTED; m <= KNOWN; m++)
    {
        Tick span = bound(m,width,slots,service);
        assert(span <= last);
        last = span;
        if (slots == 256) previous_bound[m] = span;
        else if (slots == CAP) assert(span <= previous_bound[m]);
        double ms = cold[input]+((double)span-sum)/3800000;
        printf("%s\t%s\t%u\t%u\t%u\t%"PRIu64"\t%"PRIu64"\t%.5f\t%.5f\t%.5f\t%.4f\n",
               label,policy_names[m],width,slots,ns,sum,span,(double)sum/span,ms,
               cold[input]/ms,100*(1-ms/cold[input]));
    }
}

static void thresholds(FILE* f, unsigned x, const char* label)
{
    const Tick baseline[] = {34573*3800,9745*3800,12221*3800};
    Tick target = minimum(sum/2,sum-ceiling(15*baseline[x],100));
    for (Release m = COMMITTED; m <= KNOWN; m++)
    {
        Tick lo = 0, hi = target/count+1;
        assert(bound(m,7,256,lo) <= target);
        assert(bound(m,7,256,hi) > target);
        while (lo+1 < hi)
        {
            Tick mid = lo+(hi-lo)/2;
            if (bound(m,7,256,mid) <= target) lo = mid;
            else hi = mid;
        }
        Tick before = bound(m,7,256,lo), after = bound(m,7,256,hi);
        assert(before <= target && after > target);
        fprintf(f,"%s\t%s\t%"PRIu64"\t%"PRIu64"\t%.3f\t%"PRIu64"\t%"PRIu64"\n",
                label,policy_names[m],target,lo,lo/3.8,before,after);
    }
}

#include "exhaustive.h"

int main(int argc, char** argv)
{
    if (argc == 2 && !strcmp(argv[1],"--small"))
    {
        small_tests();
        return 0;
    }
    assert(argc == 4);
    FILE* f = fopen(argv[3],"w");
    assert(f);
    fputs("input\trelease\tmax_span_ticks\tlast_service_ticks\tlast_service_ns\tmin_span_ticks\tmin_span_next_tick\n",f);
    const char* labels[] = {"raddbg","radbin","lnk"};
    const unsigned w[] = {8,7,7,7,16};
    const unsigned d[] = {0,0,500,1000,0};
    (void)names;
    puts("input\trelease\tworkers\tslots\tservice_ns\twork_ticks\tmin_ticks\tmax_phase_x\tmin_cold_ms\tmax_cold_x\tmax_cold_saving_pct");
    for (unsigned x = 0; x < 3; x++)
    {
        load(labels[x],argv[1],argv[2]);
        thresholds(f,x,labels[x]);
        evaluate(x,labels[x],7,500,1);
        for (unsigned t = 0; t < sizeof(w)/sizeof(*w); t++)
        {
            evaluate(x,labels[x],w[t],d[t],256);
            evaluate(x,labels[x],w[t],d[t],CAP);
        }
    }
    assert(!fclose(f));
    return 0;
}
