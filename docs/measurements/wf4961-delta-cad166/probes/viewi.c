#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "probeinit/src/buster/compiler/initprobe.h"
int main(int argc,char**argv){
if(fread(wcounts,sizeof(wcounts),1,stdin)!=1)return 1;
if(argc>1){
int j=atoi(argv[1]);RowFreq*r=&wcounts[j];
for(unsigned i=0;i<r->nf;i++)printf("%u.%x/%04x ",r->offs[i],r->types[i],r->bf[i]&65535);puts("");
for(unsigned i=0;i<=128;i++)if(r->sizes[i])printf("%u:%u ",i,r->sizes[i]);puts("");
for(unsigned i=0;i<128&&i<r->count;i++)printf("%u ",r->sample[i]);puts("");
}else{
for(int j=0;j<=8192;j++){RowFreq*r=&wcounts[j];if(!r->rows)continue;
printf("%u %u %u %u %x %u %u/%u %u/%u %u/%u/%u/%u/%u\n",r->nt,j,r->stride,r->nf,r->flags,r->fields,r->subcalls,r->calls,r->fresh,r->rows,r->array,r->ptr,r->nested,r->bit,r->scalar);}
}
return 0;
}
