#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "probe/src/buster/compiler/delta_probe.h"
static int order(const void *a,const void*b){const ShapeFreq*x=a,*y=b;return (x->cn<y->cn)-(x->cn>y->cn);}
int main(int argc,char**argv){
FILE*f=fopen(argv[1],"r");if(!f||fread(&dt,sizeof(dt),1,f)!=1)return 1;
const char*const labels[]={"stmts","expr","outer iter","atoms","calls","warm leaves","rare atoms","postfix","field","infix","reduce","bin","assign","assign hot","bin hot","bin slow","push","tokens","depth1 tokens","depth1 expr","depth1 mops","21","22","23","24","25","lex calls","lex toks","28","tile tokens","tiles","funcs","direct calls","direct fast","args","leaf args"};
for(unsigned i=0;i<36;i++)if(dt.stats[i])printf("%s=%lu ",labels[i],dt.stats[i]);puts("");
for(int a=0;a<4;a++){printf("%s: ",(const char*[]){"Atom","Postfix","Infix","Reduce"}[a]);for(int i=0;i<256;i++)if(dt.operands[a][i]>dt.stats[1]/150)printf("%02d:%lu ",i,dt.operands[a][i]);puts("");}
for(int a=0;a<4;a++){printf("%s: ",(const char*[]){"mops","stmt","cond","other"}[a]);for(int i=0;i<24;i++)printf("%lu ",dt.mop_hist[a][i]);puts("");}
printf("stmt prefix: ");for(int a=0;a<256;a++)for(int b=0;b<256;b++)if(dt.kind[a][b]>dt.stats[0]/75)printf("%d,%d=%lu ",a,b,dt.kind[a][b]);puts("");
qsort(dt.freq,32768,sizeof(ShapeFreq),order);
if(argc>2)for(int i=0;i<atoi(argv[2]);i++){ShapeFreq r=dt.freq[i];printf("%7lu %7lu %7lu | ",r.cn,r.ntok,r.nmop);for(uint64_t t=r.shape;t;t>>=8)printf("%02d ",(int)(t&255));puts("");}
return 0;}
