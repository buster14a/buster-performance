// Check serialization, progress, admission and synthetic CI latency.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
typedef struct { int k,cls,number; char v; long long enqueue,lock,done; } Turn;
static int cmp(const void *p,const void *q) {
    double x=*(const double*)p,y=*(const double*)q;
    return (x>y)-(x<y);
}
int main(int argc,char **argv)
{
    assert(argc==2);
    FILE *f=fopen(argv[1],"r");
    Turn log[1000]={0}; int n=0,cnt[24]={0},seen=0,maxActive=0,maxNew=0;
    int by[4]={0},last[4]={0},gaps[4]={0},lag[4]={0},early[4]={0};
    double ci[1000]={0},sum=0; int probes=0;
    char name[64];
    while(fscanf(f,"%63s",name)==1){
        Turn *s=log+n;
        assert(n<1000&&fscanf(f,"%d %lld %lld %lld",&s->number,&s->enqueue,&s->lock,&s->done)==4);
        assert((!n||log[n-1].done<=s->lock)&&s->lock>=s->enqueue&&s->done>=s->lock);
        if(!strcmp(name,"ci")){
            s->v='c';
            if(seen<288) { ci[probes]=(s->lock-s->enqueue)*.001; sum+=ci[probes++]; }
        } else {
            assert(sscanf(name,"%c-%d-%d",&s->v,&s->cls,&s->k)==3 && s->k>=0 && s->k<24 && s->k%4==s->cls);
            assert(++cnt[s->k]==s->number);
            int c=s->cls;
            if(seen-last[c]>gaps[c]) gaps[c]=seen-last[c];
            last[c]=++seen;
            by[c]++;
            if(seen<=144)early[c]++;
            for(int j=0;j<4;j++) if(by[c]-by[j]>lag[c])lag[c]=by[c]-by[j];
        }
        n++;
    }
    assert(feof(f)&&fclose(f)==0);
    for(int k=0;k<24;k++)assert(cnt[k]==12);
    for(int i=0;i<n;i++){
        int active=0,modern=0,concurrent[4]={0};
        for(int j=0;j<n;j++)
            if(log[j].enqueue<=log[i].lock && log[j].done>=log[i].lock && log[j].v!='c'){
                active++;
                if(log[j].v=='n') {
                    modern++;
                    assert(++concurrent[log[j].cls]==1);
                }
            }
        if(active>maxActive)maxActive=active;
        if(modern>maxNew)maxNew=modern;
    }
    assert(seen==288 && probes>0);
    qsort(ci,probes,sizeof(double),cmp);
    printf("%d sweeps holds across 24 jobs. Peak requesting (including active) old+new/new %d/%d. %d CI waits ms mean/p50/p95/max %.1f/%.1f/%.1f/%.1f\n",
       seen,maxActive,maxNew,probes,sum/probes,ci[(probes-1)/2],ci[(probes*95-1)/100],ci[probes-1]);
    for(int i=0;i<4;i++)printf("class%d first half %d total %d max gap %d max lead %d\n",i,early[i],by[i],gaps[i],lag[i]);
    return 0;
}
