#include <stdint.h>
#include <stdio.h>
#define VIEW
#include "probeflat/src/buster/compiler/initprobe.h"
int main(void){
if(fread(&wcounts,sizeof(wcounts),1,stdin)!=1)return 1;
for(unsigned j=0;j<wcounts.n;++j){
WfFlatPoint*r=&wcounts.rows[j];
printf("%u %2u %2u %2u %2u %2u %2u %2u",r->alt,r->stride,r->nf,r->nv,r->nid,r->nwide,r->lo,r->straddle);
for(unsigned i=0;i<r->nf;i++)printf(" %u:%u",r->sb[i]&63,r->sb[i]>>8);
puts("");
} return 0;}
