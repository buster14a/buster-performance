#include "divisors.h"
#include <inttypes.h>
#include <stdio.h>
extern uint32_t (*q32[])(uint32_t),(*r32[])(uint32_t),(*z32[])(uint32_t,uint32_t,uint32_t *);
extern uint64_t (*q64[])(uint64_t),(*r64[])(uint64_t),(*z64[])(uint64_t,uint64_t,uint64_t *);
extern unsigned long compound(unsigned long*,unsigned long);
static uint64_t rng=UINT64_C(0x463215a8bfc510ee);
static uint64_t next(void){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;return rng;}
int main(void)
{
    uint64_t checks=0, errors=0;
    for (unsigned w=32;w<=64;w+=32) {
        uint64_t mask=w==32?UINT32_MAX:UINT64_MAX;
        for (unsigned i=0;i<divisor_count;++i) {
            volatile uint64_t dv=divisor_at(i,w);
            uint64_t d=dv,maxq=mask/d;
            for (unsigned k=0;k<513;++k) {
                uint64_t x=next()&mask,y=next()&mask, edge=x/d*d;
                switch(k%11u) {
                    case 0:x=0;break;case 1:x=mask;break;case 2:x=d-1;break;
                    case 3:x=d;break;case 4:x=(d+1)&mask;break;
                    case 5:x=(maxq*d-1)&mask;break;case 6:x=maxq*d;break;
                    case 7:x=(edge+1)&mask;break;case 8:x=(edge-1)&mask;break;
                }
                uint64_t q,r,z,called;
                if (w==32) {uint32_t count=0;q=q32[i]((uint32_t)x);r=r32[i]((uint32_t)x);z=z32[i]((uint32_t)x,(uint32_t)y,&count);called=count;}
                else {uint64_t count=0;q=q64[i](x);r=r64[i](x);z=z64[i](x,y,&count);called=count;}
                uint64_t eq=x/d,er=x%d,ez=((x+y)*(eq^(y%d))+(x^(y/d)))&mask;
                if ((q!=eq || r!=er || z!=ez || called!=1) && errors<5) {
                    fprintf(stderr,"width %u case %u divisor %" PRIu64 " x %" PRIu64 " q/r/z %" PRIu64 "/%" PRIu64 "/%" PRIu64 "\n",w,i,d,x,q,r,z);
                }
                checks+=3; errors+=q!=eq;errors+=r!=er;errors+=z!=ez||called!=1;
            }
        }
    }
    for (unsigned i=0;i<65536;++i) {
        unsigned long v[2]={next(),next()},a=v[0],b=v[1],d=next()|1;
        unsigned long observed=compound(v,d);
        errors+=observed!=b/10+a/d || v[0]!=a%7 || v[1]!=b; ++checks;
    }
    printf("%" PRIu64 " generated calls, %" PRIu64 " mismatches\n",checks,errors);
    return errors!=0;
}
