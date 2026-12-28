// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Verify witness feasibility without using the simulator, choice heuristics,
// supplied worker assignments, or precomputed graph distances.
#include "trace_reader.h"
#include <stdbool.h>
#include <inttypes.h>

typedef struct { Tick t; unsigned j; } Start;
static Start event[CAP];
static Tick at[CAP], done[CAP], publication[CAP], caller[CAP];
static int compare_start(const void* l, const void* r)
{
    const Start *a=l, *b=r;
    if (a->t!=b->t) return a->t<b->t ? -1:1;
    return (a->j>b->j)-(a->j<b->j);
}

static bool check(unsigned lanes, unsigned limit, unsigned rule, Tick cost, Tick span, unsigned high)
{
    if (!lanes || lanes>16 || !limit || rule>2 || !span) return false;
    for (unsigned i=1;i<=count;i++) {
        if (at[i]>=span || jobs[i].cost>span-at[i]) return false;
        done[i]=at[i]+jobs[i].cost;
        Tick t=publication[i-1]>done[i] ? publication[i-1]:done[i];
        if (cost>span-t) return false;
        publication[i]=t+cost;
        event[i-1]=(Start){at[i],i};
        caller[i]=jobs[i].parent ? UINT64_MAX:0;
    }
    if (publication[count]!=span) return false;
    for (unsigned j=1;j<=count;j++) {
        for (unsigned e=jobs[j].edge;e;e=edges[e].next) {
            unsigned k=edges[e].to;
            if (caller[k]>done[j]) caller[k]=done[j];
        }
    }
    for (unsigned j=1;j<=count;j++) {
        if (!rule && at[j]<publication[jobs[j].parent]) return false;
        if (rule==1 && at[j]<caller[j]) return false;
    }
    // A worker is reusable at finish, a slot only at publication.
    qsort(event,count,sizeof(*event),compare_start);
    Tick available[16]={0};
    unsigned committed=0, peak=0;
    for (unsigned i=0;i<count;i++) {
        unsigned j=event[i].j, k=0;
        while (k<lanes && available[k]>at[j]) ++k;
        if (k==lanes) return false;
        available[k]=done[j];
        while (committed<count && publication[committed+1]<=at[j]) ++committed;
        if (committed>i) return false;
        unsigned held=i+1-committed;
        if (held>limit) return false;
        if (held>peak) peak=held;
    }
    return peak==high;
}

int main(int argc, char** argv)
{
    (void)names;
    assert(argc==4);
    FILE* f=fopen(argv[3],"r");
    assert(f);
    unsigned cases=0, starts=0, negative=0;
    const char* const unit[]={"raddbg","radbin","lnk"};
    const char* const release[]={"committed","hint","known"};
    const unsigned w[]={8,7,7,7,16}, d[]={0,0,1900,3800,0};
    for (unsigned u=0;u<3;u++) {
        load(unit[u],argv[1],argv[2]);
        for (unsigned t=0;t<5;t++) for (unsigned rule=0;rule<3;rule++) {
            char name[32], policy[32], line[256];
            unsigned width, slots, n, peak;
            Tick delay, span;
            assert(fgets(line,sizeof line,f));
            assert(sscanf(line,"case %31s %31s %u %u %"SCNu64" %u %"SCNu64" %u",
                          name,policy,&width,&slots,&delay,&n,&span,&peak)==8);
            assert(!strcmp(name,unit[u]) && !strcmp(policy,release[rule]));
            assert(n==count && width==w[t] && slots==256 && delay==d[t]);
            for (unsigned i=1;i<=count;i++) {
                unsigned id;
                assert(fgets(line,sizeof line,f) && sscanf(line,"%u %"SCNu64,&id,&at[i])==2);
                assert(id==jobs[i].id);
            }
            assert(check(width,slots,rule,delay,span,peak));
            ++cases;
            starts+=count;
            assert(!check(width,slots,rule,delay,span-1,peak));
            assert(!check(width,peak-1,rule,delay,span,peak));
            assert(!check(1,slots,rule,delay,span,peak));
            negative+=3;
            if (rule!=2) {
                unsigned j=1;
                while (j<=count && !jobs[j].parent) ++j;
                assert(j<=count && at[j]>0);
                Tick prior=at[j];
                at[j]=0;
                assert(!check(width,slots,rule,delay,span,peak));
                at[j]=prior;
                ++negative;
            }
        }
    }
    assert(fgetc(f)==EOF && !ferror(f) && !fclose(f));
    printf("cases=%u starts=%u invalid_variants_rejected=%u\n",cases,starts,negative);
}
