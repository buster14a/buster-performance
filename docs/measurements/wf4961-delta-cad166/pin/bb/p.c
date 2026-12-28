#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
typedef struct {
    uint64_t ip,end;
    uint32_t n,l,s,c,j;
    uint64_t cnt,t;
} Rec;
typedef struct { uint64_t n,l,s,j,c,t,x,h,r,u;} Stats;
typedef struct { uint64_t ip,size; char name[192]; Stats st; } Func;
static Rec r[1000000]; static uint32_t nr;
static Func a[32000];static int na;
static uint64_t heat[1<<24],in[1<<24],br[1<<24];
static int cmp(const void *x,const void *y) { return (((Func*)y)->st.n > ((Func*)x)->st.n) - (((Func*)y)->st.n < ((Func*)x)->st.n);}
static Func* lookup(uint64_t ip) {
    int l=0,h=na;
    while(l+1<h){ int m=(l+h)>>1; if(a[m].ip<=ip)l=m;else h=m; }
    return &a[l];
}
static void add(Stats *s,const Rec *p){
    s->n+=p->n*p->cnt; s->l+=p->l*p->cnt; s->s+=p->s*p->cnt; s->j+=p->j*p->cnt;
    s->c+=p->c*p->cnt; s->t+=p->t;
}
static void show(const Stats *s, const char*name, double all, uint64_t sz){
    printf("%10lu %5.2f %8lu %8lu %8lu %8lu %8lu %8lu %8lu %8lu %6lu %s\n",s->n,100*s->n/all,s->l,s->s,s->j,s->c,s->x,s->h,s->r,s->u,sz,name);
}
int main(int argc,char**argv){
    if(argc<3)return 1;
    char path[512],buf[1024],name[192],letter; unsigned long ip,size;
    sprintf(path,"%s.nm",argv[1]); FILE *f=fopen(path,"r");
    while(fgets(buf,sizeof buf,f))if(sscanf(buf,"%lx %lx %c %191s",&ip,&size,&letter,name)==4 && (letter=='t'||letter=='T'||letter=='W') && size){
        if(na&&ip==a[na-1].ip)continue;
        a[na].ip=ip; a[na].size=size;strcpy(a[na++].name,name);
    }
    fclose(f);
    sprintf(path,"%s.%s.bins",argv[1],argv[2]);f=fopen(path,"rb");if(!f)return 1;
    nr=fread(r,sizeof(Rec),1000000,f);fclose(f); Stats tot={0};
    for(uint32_t i=0;i<nr;i++) {
        Rec *p=&r[i]; Func *u=lookup(p->ip);add(&u->st,p);add(&tot,p);
        if(u->ip==p->ip){u->st.r+=p->cnt;tot.r+=p->cnt;}
        if(p->ip>=1u<<24 || p->end>=1u<<24)continue;
        if(p->c){ br[p->end]+=p->cnt; in[p->end]+=p->t; }
        heat[p->ip]+=p->cnt; heat[p->end+1]-=p->cnt;
    }
    uint64_t cur=0;
    for(uint64_t i=0x200000;i<1<<24;i++){
        cur+=heat[i]; heat[i]=cur; if(cur){lookup(i)->st.u++;tot.u++;}
        if(!br[i])continue;
        Func *u=lookup(i);
        uint64_t x=in[i], y=br[i]-x,m=x<y?x:y;
        uint64_t h=m?(-x*0.0-x*log2((double)x/br[i])-y*log2((double)y/br[i])):0;
        u->st.x+=m;tot.x+=m;u->st.h+=h;tot.h+=h;
    }
    if(argc>3){
        if(!strcmp(argv[3],"annotate")){
            while(fgets(buf,sizeof buf,stdin)){
                int sp=0;
                if(sscanf(buf," %lx:%n",&ip,&sp)==1&&sp&&ip<1<<24){
                    printf("%8lu ",heat[ip]);
                    if(br[ip])printf("%3.0f%% %6lu ",100.*in[ip]/br[ip], in[ip]<br[ip]-in[ip]?in[ip]:br[ip]-in[ip]);else printf("            ");
                }
                fputs(buf,stdout);
            }
        }else if(!strcmp(argv[3],"rank")){
            for(uint64_t i=0;i<1<<24;i++)if(br[i]){ Func*u=lookup(i);printf("%lu %lu %lu %lx %s+%lx\n", in[i]<br[i]-in[i]?in[i]:br[i]-in[i],br[i],in[i],i,u->name,i-u->ip); }
        }
        return 0;
    }
    printf("      insn   pct    loads   stores      brs     cond minority  entropy    calls    span   size function\n");
    show(&tot,"total",tot.n,0);qsort(a,na,sizeof(Func),cmp);
    for(int i=0;i<na&&a[i].st.n;i++)show(&a[i].st,a[i].name,tot.n,a[i].size);
}
