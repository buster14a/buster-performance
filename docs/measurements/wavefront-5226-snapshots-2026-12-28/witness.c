// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Feasible *offline* schedules for the fixed historical graph. Priorities
// know costs and ordinals on purpose. Never use these as online results.
#include "trace_reader.h"
#include <inttypes.h>
#include <stdbool.h>

enum { COMMIT, HINT, KNOWN, SLOTS=256 };
static const char* const release[]={"committed","hint","known"};
static unsigned via[CAP], topo[CAP], first_child[CAP], next_child[CAP];
static Tick distance[CAP], critical[CAP], score[CAP];
static Tick minspan[3][17][3];
static unsigned preferred, reserve, pending, heap[CAP];
static uint8_t state[CAP];
static unsigned mode, width;
static Tick service;
static unsigned horizon, allowance;
static bool restricted, admitted[CAP];

typedef struct {
    Tick start[CAP], span;
    unsigned peak, weight, scheme, reserved, stage;
} Plan;
static Plan here, best;
static Tick max_tick(Tick a, Tick b) { return a>b ? a:b; }

static void graph(void)
{
    // One possible choice of supplying callers for the ranking only.
    // The dispatcher may use an earlier completion by any caller.
    bool known[CAP]={0};
    memset(first_child,0,sizeof(first_child));
    for (unsigned i=1;i<=count;i++) {
        unsigned p=jobs[i].parent;
        next_child[i]=first_child[p];
        first_child[p]=i;
        distance[i]=p ? UINT64_MAX:0;
        via[i]=0;
    }
    for (unsigned k=1;k<=count;k++) {
        unsigned j=0;
        for (unsigned i=1;i<=count;i++)
            if (!known[i] && (!j || distance[i]<distance[j])) j=i;
        assert(j && distance[j]!=UINT64_MAX);
        known[j]=true;
        topo[k]=j;
        for (unsigned e=jobs[j].edge;e;e=edges[e].next) {
            unsigned v=edges[e].to;
            if (distance[v]>distance[j]+jobs[j].cost) {
                distance[v]=distance[j]+jobs[j].cost;
                via[v]=j;
            }
        }
    }
}

static void tails(void)
{
    // A unit must finish early enough for its own and all later publications.
    // Give extra priority to a supplying job with long dependent chains.
    memset(critical,0,sizeof(critical));
    for (unsigned k=count;k;k--) {
        unsigned i=mode==HINT ? topo[k]:k;
        Tick tail=service*(count+1-i);
        if (mode==COMMIT) {
            for (unsigned c=first_child[i];c;c=next_child[c])
                tail=max_tick(tail,service+critical[c]);
            if (i<count) tail=max_tick(tail,service+critical[i+1]-jobs[i+1].cost);
        }
        critical[i]=jobs[i].cost+max_tick(tail,critical[i]);
        if (mode==HINT && via[i])
            critical[via[i]]=max_tick(critical[via[i]],critical[i]);
    }
}

static bool better(unsigned a, unsigned b)
{
    return score[a]>score[b] || (score[a]==score[b] && a<b);
}

static void offer(unsigned id)
{
    if (state[id]) return;
    if (restricted && !admitted[id]) {
        state[id]=5;
        return;
    }
    state[id]=1;
    unsigned p=++pending;
    while (p>1 && better(id,heap[p/2])) {
        heap[p]=heap[p/2];
        p/=2;
    }
    heap[p]=id;
}

static unsigned take(void)
{
    while (pending) {
        unsigned id=heap[1], end=heap[pending--], pos=1;
        while (2*pos<=pending) {
            unsigned child=2*pos;
            if (child<pending && better(heap[child+1],heap[child])) child++;
            if (!better(heap[child],end)) break;
            heap[pos]=heap[child];
            pos=child;
        }
        heap[pos]=end;
        if (state[id]==1) return id;
    }
    return 0;
}

static void finish_job(unsigned j)
{
    if (mode==HINT)
        for (unsigned e=jobs[j].edge;e;e=edges[e].next) offer(edges[e].to);
    state[j]=3;
}

static void commit_job(unsigned j)
{
    assert(state[j]==3);
    if (mode==COMMIT)
        for (unsigned c=first_child[j];c;c=next_child[c]) offer(c);
    state[j]=4;
}

static void schedule(unsigned scheme, unsigned weight)
{
    unsigned lane[16], busy=0, prefix=0, held=0;
    Tick t=0, publish=UINT64_MAX;
    memset(state,0,count+1);
    pending=0;
    restricted=allowance>0;
    here.peak=0;
    for (unsigned i=1;i<=count;i++) {
        Tick priority=critical[i];
        if (scheme==1) priority=jobs[i].cost;
        if (scheme==2) priority=critical[i]+jobs[i].cost;
        if (scheme==3) priority=critical[i]-jobs[i].cost+jobs[i].cost/4;
        if (scheme==4) priority=critical[i]+jobs[i].cost*3;
        score[i]=1024*priority+(Tick)weight*(count-i);
        if (mode==KNOWN || !jobs[i].parent) offer(i);
    }
    while (prefix<count) {
        for (unsigned k=0;k<busy;) {
            unsigned j=lane[k];
            if (here.start[j]+jobs[j].cost==t) {
                finish_job(j);
                lane[k]=lane[--busy];
            } else ++k;
        }
        if (publish==t) {
            commit_job(++prefix);
            --held;
            publish=UINT64_MAX;
        }
        while (prefix<count && state[prefix+1]==3 && publish==UINT64_MAX) {
            if (service) {
                publish=t+service;
                break;
            }
            commit_job(++prefix);
            --held;
        }
        if (restricted && prefix>=horizon) {
            restricted=false;
            for (unsigned i=horizon+1;i<=count;i++) if (state[i]==5) {
                state[i]=0;
                offer(i);
            }
        }
        while (prefix<count && busy<width && held<SLOTS) {
            unsigned j=prefix+1;
            if (state[j]==1 && (held+1==SLOTS || preferred)) {
                // Leave a stale queue entry. take() skips it later.
            } else if (reserve && held>=SLOTS-reserve) {
                // Preserve capacity for a burst of newly eligible jobs
                // following a long caller. Earlier ranks have first claim.
                j=0;
                for (unsigned i=prefix+1;i<=count && i<=prefix+reserve;i++)
                    if (state[i]==1 && (!j || better(i,j))) j=i;
            } else j=take();
            if (!j) break;
            assert(state[j]==1);
            state[j]=2;
            here.start[j]=t;
            lane[busy++]=j;
            if (++held>here.peak) here.peak=held;
        }
        if (prefix<count) {
            Tick next=publish;
            for (unsigned k=0;k<busy;k++) {
                unsigned j=lane[k];
                Tick done=here.start[j]+jobs[j].cost;
                if (done<next) next=done;
            }
            assert(next>t && next<UINT64_MAX);
            t=next;
        }
    }
    assert(!held && !busy);
    if (t<best.span) {
        here.span=t;
        here.scheme=scheme+10*preferred;
        here.weight=weight;
        here.reserved=reserve;
        here.stage=allowance;
        best=here;
    }
}

// For release on completion, pick a sparse set of valuable late jobs to
// hold through a long arrival path with substantial suffix work. Include
// each required supplying chain in its slot cost. The plan is offline.
static void early_set(void)
{
    memset(admitted,0,sizeof admitted);
    for (unsigned i=1;i<=horizon;i++) admitted[i]=true;
    unsigned taken=0;
    for (unsigned k=horizon;k;k=via[k])
        if (!admitted[k]) { admitted[k]=true; taken++; }
    while (taken<allowance) {
        unsigned top=0, n=1;
        Tick value=0;
        for (unsigned i=horizon+1;i<=count;i++) if (!admitted[i]) {
            unsigned charge=0;
            Tick work=0;
            for (unsigned k=i;k && !admitted[k];k=via[k]) {
                work+=jobs[k].cost;
                ++charge;
            }
            if (taken+charge<=allowance && work*n>value*charge) {
                top=i; n=charge; value=work;
            }
        }
        if (!top) break;
        for (unsigned k=top;k && !admitted[k];k=via[k]) {
            admitted[k]=true;
            ++taken;
        }
    }
}

static void solve(const char* label, Tick cold, FILE* evidence)
{
    tails();
    best.span=UINT64_MAX;
    // Integer ticks of priority bonus per earlier rank, times 1024.
    reserve=0;
    allowance=0;
    for (preferred=0;preferred<=1;preferred++) {
        for (unsigned scheme=0;scheme<5;scheme++) {
            if (mode==KNOWN && (scheme==2 || scheme==4 || (!service && scheme))) continue;
            schedule(scheme,0);
            for (unsigned weight=1;weight<=400000000;weight+=1+weight/5)
                schedule(scheme,weight);
        }
    }
    Tick bound=minspan[mode][width][service/1900];
    if (best.span-bound>1000) {
        const unsigned r[]={8,16,24,32,48,64,96,128,160,192,224};
        const unsigned weights[]={0,65536,262144,1048576,2097152,4194304};
        for (unsigned i=0;i<sizeof r/sizeof *r;i++) {
            reserve=r[i];
            for (preferred=0;preferred<=1;preferred++) for (unsigned scheme=0;scheme<5;scheme++)
                for (unsigned k=0;k<sizeof weights/sizeof *weights;k++)
                    schedule(scheme,weights[k]);
        }
    }
    if (mode==HINT && best.span-bound>10000) {
        Tick longest=0, suffix=0;
        horizon=count;
        for (unsigned i=count;i;i--) {
            Tick score_at_cut=distance[i]+jobs[i].cost+suffix/width;
            if (score_at_cut>longest) { longest=score_at_cut; horizon=i; }
            suffix+=jobs[i].cost;
        }
        const unsigned grants[]={64,96,128,160,192,208,216,224,232,240,244,248,250,252,254,255};
        const unsigned penalties[]={0,65536,262144,1048576,2097152};
        for (unsigned a=0;a<sizeof grants/sizeof *grants;a++) {
            allowance=grants[a];
            early_set();
            for (reserve=0;reserve<=32;reserve+=16)
                for (preferred=0;preferred<=1;preferred++)
                    for (unsigned scheme=0;scheme<=4;scheme+=2)
                        for (unsigned k=0;k<sizeof penalties/sizeof *penalties;k++)
                            schedule(scheme,penalties[k]);
        }
    }
    assert(bound && best.span>=bound && best.peak<=SLOTS);
    printf("%s\t%s\t%u\t%u\t%"PRIu64"\t%u\t%u\t%u\t%u\t%u\t%"PRIu64"\t%"PRIu64"\t%"PRIu64
           "\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n",label,release[mode],width,SLOTS,service*10/38,best.scheme,best.weight,
           best.reserved,best.stage,best.peak,sum,bound,best.span,(double)sum/best.span,(double)sum/bound,
           (double)cold/(cold-sum+best.span),(double)cold/(cold-sum+bound),(double)(best.span-bound)/3800);
    fprintf(evidence,"case\t%s\t%s\t%u\t%u\t%"PRIu64"\t%u\t%"PRIu64"\t%u\n",
            label,release[mode],width,SLOTS,service,count,best.span,best.peak);
    for (unsigned i=1;i<=count;i++)
        fprintf(evidence,"%u\t%"PRIu64"\n",jobs[i].id,best.start[i]);
}

static void read_limits(const char* label, const char* file)
{
    FILE* f=fopen(file,"r");
    char line[512], input[32], policy[32];
    assert(f && fgets(line,sizeof line,f));
    memset(minspan,0,sizeof(minspan));
    while (fgets(line,sizeof line,f)) {
        Tick work, bound;
        unsigned w,k,d;
        assert(sscanf(line,"%31s%31s%u%u%u%"SCNu64"%"SCNu64,input,policy,&w,&k,&d,&work,&bound)==7);
        if (strcmp(input,label) || k!=SLOTS) continue;
        assert(w<=16 && !(d%500) && d<=1000 && work==sum);
        unsigned m=0;
        while (m<3 && strcmp(policy,release[m])) ++m;
        assert(m<3 && !minspan[m][w][d/500]);
        minspan[m][w][d/500]=bound;
    }
    assert(!ferror(f) && !fclose(f));
}

int main(int argc, char **argv)
{
    (void)names;
    assert(argc==5);
    FILE* out=fopen(argv[4],"w");
    assert(out);
    const char* label[]={"raddbg","radbin","lnk"};
    Tick cold[]={34573*3800,9745*3800,12221*3800};
    unsigned w[]={8,7,7,7,16}, d[]={0,0,1900,3800,0};
    puts("input\trelease\tworkers\tslots\tservice_ns\trank\tweight\treserved\tgrant\tpeak\twork\tlower_ticks\tfeasible_ticks\tphase_x\tmax_phase_x\tcold_x\tmax_cold_x\tgap_us");
    for (unsigned x=0;x<3;x++) {
        load(label[x],argv[1],argv[2]);
        graph();
        read_limits(label[x],argv[3]);
        for (unsigned a=0;a<5;a++) {
            width=w[a]; service=d[a];
            for (mode=0;mode<3;mode++) solve(label[x],cold[x],out);
        }
    }
    assert(!fclose(out));
}
