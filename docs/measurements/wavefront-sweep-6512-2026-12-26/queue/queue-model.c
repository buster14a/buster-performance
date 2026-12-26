// Compare queue policies. One simulated CI request per run, sampled uniformly over the sweep workload.
// The CI request is a passive probe. It does not change lock acquisition order or occupy the machine.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <math.h>

enum { N=13, R=20000 };
typedef struct { char id[40]; int count, cls; double sec[120],total; } Job;
static Job jobs[N];
typedef struct { double first,last,wait,own[N],ci,shorts,full,peak; } Stats;
static void load(void){
    char line[1024],sweep[40],name[120],id[40];
    int n=0;
    double longest=0,held=0,original,shortened;
    FILE* file=fopen("replay.tsv","r");
    assert(file);
    while(fgets(line,sizeof line,file)) {
        Job* j=&jobs[n];
        if(sscanf(line,"cell %39s %119s %lf %lf",sweep,name,&original,&shortened)==4) {
            assert(n<N);
            if(!j->count || held+longest>=100) {
                held=0.17;longest=0;
                j->count++;
            }
            double seconds=original+0.11;
            held+=seconds;
            if(held>=120)fprintf(stderr,"budget overrun %s %s %.2fs\n",sweep,name,held);
            longest=fmax(longest,seconds);
            j->sec[j->count-1]=held+0.56;
        }else if(sscanf(line,"summary %39s",id)==1) {
            assert(!strcmp(id,sweep));
            j->cls=(strstr(line,"64 first,")!=NULL)*2+(strstr(line,"-O2")!=NULL);
            strcpy(j->id,id);
            for(int i=0;i<j->count;i++)j->total+=j->sec[i];
            n++;
        }
    }
    assert(n==N&&fclose(file)==0);
}
static Stats simulation(int *order,int cap,int pause,int spacing,double probe){
    double ready[N]={0},requested[500],ends[500];
    int steps[N]={0},entered[N]={0},taken[4]={0};
    for(int i=0;i<N;i++){
        int grp=cap==1?jobs[order[i]].cls:0;
        if(taken[grp]<cap) {
            entered[i]=1;
            ready[i]=i*spacing;
            taken[grp]++;
        }
    }
    Stats out={0};
    double t=0;
    int m=0;
    for(int finished=0;finished<N;) {
        int which=-1;
        for(int i=0;i<N;i++)
            if(entered[i]&&steps[i]<jobs[order[i]].count&&(which<0||ready[i]<ready[which]))which=i;
        assert(which>=0 && m<500);
        requested[m]=ready[which];
        t=fmax(t,ready[which]);
        Job* j=&jobs[order[which]];
        t+=j->sec[steps[which]++];
        ends[m++]=t;
        if(steps[which]==j->count){
            if(!finished++)out.first=t;
            out.last=t;
            out.own[order[which]]=t-which*spacing-j->total;
            out.wait+=out.own[order[which]]/N;
            out.peak=fmax(out.peak,out.own[order[which]]);
            if(j->cls>=2)out.full+=out.own[order[which]]/9;
            else out.shorts+=out.own[order[which]]/4;
            for(int i=0;i<N;i++) if(!entered[i]&&(cap!=1||jobs[order[i]].cls==j->cls)) {
                entered[i]=1;ready[i]=fmax(t,i*spacing);
                break;
            }
        } else ready[which]=t+pause;
    }
    probe*=t;
    for(int i=0;i<m;i++)if(requested[i]<=probe)out.ci=fmax(out.ci,ends[i]-probe);
    return out;
}
static int compare(const void* a,const void* b){
    double x=*(const double*)a,y=*(const double*)b;
    return (x>y)-(x<y);
}
static void experiment(int cap,int pause,int spacing){
    unsigned seed=6512,probeSeed=51413;
    double ci[R],late=0,worse=0,maxloss=0;
    Stats sum={0};
    for(int t=0;t<R;t++){
        int order[N];
        for(int i=0;i<N;i++)order[i]=i;
        for(int i=N-1;i>0;i--){
            int k=rand_r(&seed)%(i+1),tmp=order[i];
            order[i]=order[k];order[k]=tmp;
        }
        double probe=(double)rand_r(&probeSeed)/RAND_MAX;
        Stats s=simulation(order,cap,pause,spacing,probe);
        Stats old=simulation(order,N,30,spacing,probe);
        sum.wait+=s.wait;sum.first+=s.first;sum.last+=s.last;sum.shorts+=s.shorts;sum.full+=s.full;sum.peak+=s.peak;
        ci[t]=s.ci;
        late+=s.ci>=600;
        for(int i=0;i<N;i++) {
            worse+=s.own[i]>old.own[i]+.001;
            maxloss=fmax(maxloss,s.own[i]-old.own[i]);
        }
    }
    qsort(ci,R,sizeof(double),compare);
    double scale=1./(60*R);
    printf("%3ds cap %2d pause %2ds: wait %.2fm (sub %.2f full %.2f worst %.2f), first %.2f all %.2f; slower %.2f%% (max %.1fm); passive CI p50/p95/max %.1f/%.1f/%.1fs >=600 %.2f%%\n",
        spacing,cap,pause,sum.wait*scale,sum.shorts*scale,sum.full*scale,sum.peak*scale,sum.first*scale,sum.last*scale,worse*100/(N*R),maxloss/60,
        ci[R/2],ci[95*R/100],ci[R-1],late*100/R);
}
int main(void){
    load();
    for(int i=0;i<=2;i++){
        int spacing=i==2?360:i*120;
        experiment(N,30,spacing);
        experiment(N,1,spacing);
        experiment(2,1,spacing);
        experiment(1,30,spacing);
        experiment(1,1,spacing);
    }
    return 0;
}
