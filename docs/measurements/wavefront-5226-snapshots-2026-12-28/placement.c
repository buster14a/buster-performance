// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Independent reader for just the two final #6506 qualification sweeps.
// Checks every raw slot and receipt, then reconstructs the published table.
// Neither this tool nor the proof of concept times a compiler.
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { NR = 25, NFILES = 8, NPAD = 8 };
static const char *names[] = {"main","head","head-again","main-again"};
static const char *corpus[] = {"sqlite3","shell","lua33","musl1336","ctest220","raddbg","radbin","lnk"};
static const char *sweep[] = {"7407dc52d9405bd8","e92e915e1b015a97"};
static const char *driver[] = {"cc","opt"};
static double minval(double a,double b) { return a < b ? a : b; }
static double maxval(double a,double b) { return a > b ? a : b; }
static int less(const void *p, const void *q) {
    uint64_t a = *(const uint64_t *)p, b = *(const uint64_t *)q;
    return (a>b)-(a<b);
}

typedef struct {
    int rounds;
    double base, head, ratio, lo, hi, control, spread, fault[2], rss[2];
} Cell;
typedef struct { uint64_t ns[NR], faults[NR], rss[NR]; } File;

static Cell summarize(const File files[NFILES], int n) {
    double low[2]={0}, high[2]={0}, fastest=1e30, slowest=0, arm[4]={0};
    Cell c = {.rounds=n};
    assert(n>=13 && n<=NR && (n&1));
    for (int i=0;i<NFILES;i++) {
        int a=i%4, side=a==1 || a==2;
        File f=files[i];
        qsort(f.ns,n,sizeof(uint64_t),less);
        qsort(f.faults,n,sizeof(uint64_t),less);
        qsort(f.rss,n,sizeof(uint64_t),less);
        double median=f.ns[n/2];
        if (!side) {
            fastest=minval(fastest,median);
            slowest=maxval(slowest,median);
        }
        low[side]+=f.ns[n-13];
        high[side]+=f.ns[12];
        arm[a]+=median;
        c.fault[side]+=f.faults[n/2]/4.0;
        c.rss[side]+=f.rss[n/2]/4.0;
    }
    c.base=(arm[0]+arm[3])/4;
    c.head=(arm[1]+arm[2])/4;
    c.ratio=c.head/c.base;
    c.lo=low[1]/high[0];
    c.hi=high[1]/low[0];
    c.control=arm[3]/arm[0];
    c.spread=100*(slowest/fastest-1);
    assert(c.lo<=c.ratio && c.ratio<=c.hi);
    return c;
}

static int clear(Cell c) {
    return c.hi<1.0075 && c.hi-c.ratio<=.005 && c.ratio-c.lo<=.005;
}

static Cell read_cell(const char *root, int d, int u, int pad) {
    char path[2048], line[1024], check[512], tag[24], prev[24], state[20];
    int written=snprintf(path,sizeof path,"%s/%s/raw/p%d-%s.raw",root,driver[d],pad,corpus[u]);
    assert(written>0 && (size_t)written<sizeof path);
    FILE *f=fopen(path,"r");
    if (!f) { perror(path); exit(2); }
    File v[NFILES]={0};
    int samples=0, first=0, warm=0, complete=0;
    while (fgets(line,sizeof line,f)) {
        assert(!complete);
        if (!strncmp(line,"first ",6)) { assert(!warm && !samples); first++; continue; }
        if (!strncmp(line,"warmup ",7)) { assert(first==8 && !samples); warm++; continue; }
        assert(first==8 && warm==16);
        if (!strncmp(line,"complete ",9)) {
            int n=samples/16;
            assert(n>=13 && (n%2) && n<=NR && samples==16*n);
            snprintf(check,sizeof check,"complete sweep=%s cell=p%d-%s copies=2 rounds=%d\n",sweep[d],pad,corpus[u],n);
            assert(!strcmp(line,check));
            complete=1;
            continue;
        }
        int r,s,copy,prior,end=0;
        uint64_t t,faults,rss;
        int k=sscanf(line,"sample round=%d slot=%d label=%23s prev=%23s state=%19s wall_ns=%"SCNu64" faults=%"SCNu64
                     " rss_kb=%"SCNu64" copy=%d prev_copy=%d%n",
                     &r,&s,tag,prev,state,&t,&faults,&rss,&copy,&prior,&end);
        assert(k==10 && !strcmp(line+end,"\n") && t);
        assert(r==samples/16+1 && s==samples%16 && r<=NR);
        int i=s/2, last=((s+15)%16)/2;
        assert(copy==i/4 && prior==last/4 && !strcmp(tag,names[i%4]) && !strcmp(prev,names[last%4]));
        assert(!strcmp(state,s%2 ? "self":"other"));
        if (s%2) {
            v[i].ns[r-1]=t;
            v[i].faults[r-1]=faults;
            v[i].rss[r-1]=rss;
        }
        samples++;
    }
    assert(complete && !ferror(f));
    assert(!fclose(f));
    int n=samples/16;
    for (int p=13;p<n;p+=2) assert(!clear(summarize(v,p)));
    Cell c=summarize(v,n);
    assert(n==NR || clear(c));
    // The pinned record has no retests. Reject a first-pass failure.
    assert(c.ratio<=1.01 && c.hi<=1.01);
    return c;
}

int main(int argc, char **argv) {
    assert(argc==4);
    FILE *summary=fopen(argv[2],"w"), *rows=fopen(argv[3],"w");
    assert(summary && rows);
    puts("driver\tcorpus\tpad\trounds\tbase_ns\thead_ns\tratio\tlo25\thi25\tmain_again\tspread_pct\tbase_faults\thead_faults\tbase_rss_kb\thead_rss_kb");
    fputs("driver\tcorpus\tplacements\tsamples\tshort\tmean_ratio\tworst_ratio\tworst_hi25\tmean_main_again\tmax_spread_pct\tmin_head_ms\tmean_head_ms\tmax_head_ms\tone_pct_min_us\tone_pct_mean_us\tfifteen_pct_mean_ms\n",summary);
    for (int d=0;d<2;d++) for (int u=0;u<8;u++) {
        double ratios=0, worst=0, hi=0, controls=0, spread=0, min=1e30, max=0, sum=0;
        int samples=0, short_cells=0;
        fprintf(rows,"| %s |",corpus[u]);
        for (int p=0;p<NPAD;p++) {
            Cell c=read_cell(argv[1],d,u,p*528);
            samples+=16*c.rounds;
            ratios+=c.ratio;
            controls+=c.control;
            worst=maxval(worst,c.ratio);
            hi=maxval(hi,c.hi);
            spread=maxval(spread,c.spread);
            min=minval(min,c.head);
            max=maxval(max,c.head);
            sum+=c.head;
            fprintf(rows," %.4f",c.ratio);
            if (c.rounds<NR) { short_cells++; fprintf(rows," (%d rounds)",c.rounds); }
            fputs(" |",rows);
            printf("%s\t%s\t%d\t%d\t%.2f\t%.2f\t%.9f\t%.9f\t%.9f\t%.9f\t%.6f\t%.2f\t%.2f\t%.2f\t%.2f\n",
                   driver[d],corpus[u],p*528,c.rounds,c.base,c.head,c.ratio,c.lo,c.hi,c.control,c.spread,
                   c.fault[0],c.fault[1],c.rss[0],c.rss[1]);
        }
        fprintf(rows," **%.4f** | %.4f | %.4f | %.2f%% |\n",ratios/NPAD,worst,controls/NPAD,spread);
        fprintf(summary,"%s\t%s\t%d\t%d\t%d\t%.8f\t%.8f\t%.8f\t%.8f\t%.5f\t%.6f\t%.6f\t%.6f\t%.4f\t%.4f\t%.6f\n",
                driver[d],corpus[u],NPAD,samples,short_cells,ratios/NPAD,worst,hi,controls/NPAD,spread,
                min/1e6,sum/NPAD/1e6,max/1e6,min/1e5,sum/NPAD/1e5,.15*sum/NPAD/1e6);
    }
    assert(!fclose(rows) && !fclose(summary) && !fflush(stdout));
}
