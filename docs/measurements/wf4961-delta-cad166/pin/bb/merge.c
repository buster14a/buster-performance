#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdbool.h>
typedef struct
{
    uint64_t ip,end;
    uint32_t n,l,s,c,j;
    uint64_t cnt,t;
} Rec;
static Rec tab[1u<<20u];
int main(int argc,char**argv)
{
    size_t cnt=0;
    for(int i=1;i<argc;i++)
    {
        FILE* f=fopen(argv[i],"rb");
        if(!f)exit(1);
        Rec x;
        uint64_t total=0;
        while(fread(&x,sizeof(x),1,f))
        {
            uint32_t idx=(uint32_t)(((x.ip*UINT64_C(0xe7037ed1a0b428db))^(x.end*UINT64_C(0x9e3779b97f4a7c15)))>>44);
            while(tab[idx].n&&(tab[idx].ip!=x.ip||tab[idx].end!=x.end||tab[idx].n!=x.n))idx=(idx+1u)&((1u<<20u)-1u);
            Rec* e=tab+idx;
            if(e->n==0){++cnt; *e=x;}
            else if(e->l!=x.l||e->s!=x.s||e->c!=x.c||e->j!=x.j)exit(3);
            else { e->cnt+=x.cnt;e->t+=x.t;}
            total+=x.cnt*x.n;
        }
        fclose(f);
        fprintf(stderr,"%11" PRIu64 " %s\n",total,argv[i]);
    }
    for(unsigned i=0;i<1u<<20u;i++)if(tab[i].n)fwrite(tab+i,sizeof(Rec),1,stdout);
    return cnt>=1000000;
}
