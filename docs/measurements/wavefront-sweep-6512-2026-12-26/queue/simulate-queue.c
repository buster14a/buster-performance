// Compare queue policies. One simulated CI request per run, sampled uniformly over the sweep workload.
// The CI request is a passive probe. It does not change lock acquisition order or occupy the machine.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <math.h>

enum { N=13, R=20000 };
typedef struct { int cls; double sec[32]; int count; double total; } Job;
static Job jobs[N]={
    { 1, { 84.425797, 84.454969 }, 0, 0 }, // 1d53b915bca07fec
    { 0, { 48.017716 }, 0, 0 }, // 3ba50a2f2b1e5749
    { 3, { 110.131664, 94.145250, 63.608891, 81.413522, 63.776990, 81.404653, 63.663246, 81.274230, 63.733571, 81.344390, 63.627733, 81.259079, 63.682925, 81.169600, 63.676391, 138.643964, 100.804429, 60.745393, 106.600128, 149.197044, 60.645977, 66.344681, 12.001165 }, 0, 0 }, // 4f58a2868c47d713
    { 1, { 84.788662, 90.809331, 96.202666, 6.333790 }, 0, 0 }, // f6263e6de13d0375
    { 2, { 86.923119, 88.004066, 92.134403, 92.424059, 10.588487 }, 0, 0 }, // 126bc6b4909b0ee3
    { 2, { 86.617731, 88.139408, 93.400344, 93.196021, 10.683434 }, 0, 0 }, // 3cb105b5cd0fc712
    { 2, { 87.348524, 88.186680, 92.316539, 92.344458, 10.617676 }, 0, 0 }, // 535b3d9d776f43b9
    { 2, { 86.911317, 88.040718, 92.315207, 92.315884, 12.937759 }, 0, 0 }, // 72b73559513518cc
    { 2, { 87.808485, 88.894979, 93.325383, 93.310498, 10.750863 }, 0, 0 }, // cc0a22cd63579cf0
    { 3, { 110.049440, 94.148227, 63.389859, 81.254330, 63.377677, 81.280515, 63.444358, 81.452208, 63.379476, 81.311370, 63.271070, 81.623631, 63.419665, 81.254087, 63.517376, 22.322335 }, 0, 0 }, // b146280fecaf59b5
    { 3, { 109.540028, 93.773162, 63.364160, 80.809076, 63.483325, 81.207579, 63.351475, 80.703724, 63.335481, 80.958218, 63.100057, 80.919310, 63.228055, 80.922494, 63.309763, 22.261082 }, 0, 0 }, // d02fd5a5329fd69b
    { 1, { 100.266126, 68.150805 }, 0, 0 }, // edc1932c07986cb2
    { 2, { 87.195717, 88.097193, 92.537760, 92.513303, 10.652379 }, 0, 0 }, // f297d8337fdbf7e1
};
typedef struct { double first,last,wait,own[N],ci,shorts,full,peak; } Stats;
static void load(void){
    for(int i=0;i<N;i++) {
        Job* j=&jobs[i];
        while(j->sec[j->count]>0)j->total+=j->sec[j->count++];
    }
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
