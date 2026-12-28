#define main main_recs
#include "p.c"
#undef main
int main(int argc,char**argv){
    if(argc != 3) return 1;
    char path[512],buf[1024],name[192],letter; unsigned long ip,size;
    sprintf(path,"%s.nm",argv[1]); FILE *f=fopen(path,"r");
    while(fgets(buf,sizeof buf,f))if(sscanf(buf,"%lx %lx %c %191s",&ip,&size,&letter,name)==4 && (letter=='t'||letter=='T'||letter=='W') && size){
        if(na&&ip==a[na-1].ip)continue;
        a[na].ip=ip; a[na].size=size;strcpy(a[na++].name,name);
    }
    fclose(f);
    sprintf(path,"%s.%s.bins",argv[1],strcmp(argv[2],"sqlite")==0?"sql":argv[2]);f=fopen(path,"rb");if(!f)return 1;
    nr=fread(r,sizeof(Rec),1000000,f);fclose(f); Stats tot={0};
    for(uint32_t i=0;i<nr;i++) {
        Rec *p=&r[i]; Func *u=lookup(p->ip);add(&u->st,p);add(&tot,p);
        if(p->ip>=1u<<24 || p->end>=1u<<24)continue;
        if(p->c){ br[p->end]+=p->cnt; in[p->end]+=p->t; }
    }
    unsigned matched=0,all=0,miss=0,rest=0,restmiss=0;
    while(fgets(buf,sizeof buf,stdin)){
        char s[120]; if(sscanf(buf,"profile %119s",s)==1)matched=strcmp(s,argv[2])==0;
        unsigned n,k,c,d;
        if(matched&&sscanf(buf,"take %lx %u %u %u %u",&ip,&n,&k,&c,&d)==5&&ip>=0x400000&&ip<0x600000){
            Func*u=lookup(ip);if(ip-u->ip>=u->size)continue;
            all+=n;miss+=k;rest+=c;restmiss+=d;
            u->st.x+=n;u->st.h+=k;u->st.r+=c;u->st.u+=d;
            printf("ip %6u %6u %6u %6u %8lu %8lu %lx %s+%lx\n",d,c,k,n,br[ip],in[ip],ip,u->name,ip-u->ip);
        }
    }
    printf("all %6u %6u %6u %6u\n",restmiss,rest,miss,all);
    qsort(a,na,sizeof(Func),cmp);
    for(int i=0;i<na;i++){
        Stats *s=&a[i].st;
        if(s->x)printf("fn %6lu %6lu %6lu %6lu %9lu %6.2f %6.2f %s\n",s->u,s->r,s->h,s->x,s->n,100.*s->n/tot.n,100.*s->u/restmiss,a[i].name);
    }
    return 0;
}
