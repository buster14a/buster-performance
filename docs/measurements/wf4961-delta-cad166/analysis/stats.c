#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

enum { LIMIT=4000, N=9, M=13 };
typedef struct {
    double x[2][M];
    int arms;
} Pair;
typedef struct {
    int nr;
    char name[32];
    Pair p[LIMIT];
} Group;

static Group g[N];
static int ng;
static int cmp(const void *x,const void *y)
{
    return (*(const double*)x > *(const double*)y) - (*(const double*)x < *(const double*)y);
}
static double q(double* d,int n,double f)
{
    qsort(d,n,sizeof(*d),cmp);
    double at=(n-1)*f;
    int a=(int)at;
    return at==a?d[a]:d[a]+(at-a)*(d[a+1]-d[a]);
}
static void load(const char* path)
{
    FILE *f=fopen(path,"r");
    char line[2048],name[32],mode[32];
    if (!f){perror(path);exit(1);}
    int base[N];
    for(int i=0;i<N;i++)base[i]=g[i].nr;
    while(fgets(line,sizeof(line),f))
    {
        if(!strncmp(line,"corpus\t",7))continue;
        int n,arm;
        double x[M];
        if(sscanf(line,"%31s %31s %d %d %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",name,mode,&n,&arm,x,x+1,x+2,x+3,x+4,x+5,x+6,x+7,x+8,x+9,x+10,x+11,x+12)!=17) { fprintf(stderr,"bad line %s",line);exit(2); }
        if(!n)continue;
        int ba=getenv("ARM0")?atoi(getenv("ARM0")):0; int ha=getenv("ARM1")?atoi(getenv("ARM1")):1; if(arm!=ba&&arm!=ha)continue; arm=(arm==ha);
        int i=0;
        while(i<ng&&strcmp(name,g[i].name))i++;
        if(i==N||n<1||n+base[i]>LIMIT||arm<0||arm>1||x[12]<.995||x[0]<=0)exit(3);
        if(i==ng)strcpy(g[ng++].name,name);
        int j=n+base[i]-1;
        if(j>=g[i].nr)g[i].nr=j+1;
        Pair *p=&g[i].p[j];
        if(p->arms&(1<<arm))exit(4);
        memcpy(p->x[arm],x,sizeof(x));
        p->arms|=1<<arm;
    }
    fclose(f);
    for(int i=0;i<ng;i++)for(int j=base[i];j<g[i].nr;j++)if(g[i].p[j].arms!=3)exit(5);
}
static unsigned rng=4961;
static unsigned sample(unsigned n)
{
    rng^=rng<<13;
    rng^=rng>>17;
    rng^=rng<<5;
    return rng%n;
}
static void report(Group* a,int col)
{
    double b[LIMIT],h[LIMIT],rat[LIMIT],blocks[LIMIT],scratch[LIMIT],boots[4096];
    int n=a->nr,m=0;
    for(int i=0;i<n;++i)
    {
        b[i]=a->p[i].x[0][col];
        h[i]=a->p[i].x[1][col];
        if(h[i]==0||b[i]==0) return;
        rat[i]=b[i]/h[i];
        if(i%2==1)blocks[m++]=sqrt(rat[i]*rat[i-1]);
    }
    double mult=col==10||col==5||col==7?1.0:1e-6;
    double mid=m?q(blocks,m,.5):rat[0];
    double lo=mid,hi=mid;
    if(m>=5&&col==2)
    {
        for(int i=0;i<4096;i++)
        {
            for(int j=0;j<m;j++)scratch[j]=blocks[sample(m)];
            boots[i]=q(scratch,m,.5);
        }
        lo=q(boots,4096,.025);hi=q(boots,4096,.975);
    }
    const char* labels[M]={"units","bytes","wallms","user","kernel","minflt","majflt","invol","instM","cycM","bmiss","kcycM","running"};
    printf("%-10s %-8s %3d %12.4f %12.4f  %8.5fx [%7.5f,%7.5f]  pairs %7.5f %7.5f %7.5f\n",a->name,labels[col],n,mult*q(b,n,.5),mult*q(h,n,.5),mid,lo,hi,q(rat,n,.25),q(rat,n,.5),q(rat,n,.75));
}
int main(int argc,char**argv)
{
    for(int i=1;i<argc;i++)load(argv[i]);
    for(int i=0;i<ng;i++)
    {
        report(&g[i],2);report(&g[i],5);
        for(int j=8;j<=11;j++)report(&g[i],j);
    }
}
