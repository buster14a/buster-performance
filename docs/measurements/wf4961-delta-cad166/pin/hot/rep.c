#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "record.h"
typedef struct Rec Rec;
typedef struct { uint64_t count, direct, external,n, branches,loads,stores,sub,calls; char name[96]; } Total;
static Total m[1<<17],g;
static void bump(Total* t,const Rec* r)
{
   ++t->count; t->direct+=r->direct; t->external+=r->external; t->n+=r->next-r->p;
   t->branches+=r->branches; t->loads+=r->loads; t->stores+=r->stores;
   t->sub+=!!r->child; t->calls+=r->calls;
}
static void add(Rec* r,const char* key)
{
   uint32_t v=1;
   for(const char* x=key;*x;++x) v=(v+(unsigned char)*x)*2654435761u;
   uint32_t i=v>>15;
   while(m[i].count && strcmp(m[i].name,key))i=(i+1)&131071u;
   strcpy(m[i].name,key);
   bump(&m[i],r);
}
static int by(const void* a,const void* b)
{
  const Total* x=a; const Total* y=b;
  return x->direct==y->direct ? 0 : x->direct>y->direct?-1:1;
}
static void out(Total* x)
{
   printf("%10lu %5.2f %10lu %7lu %6.1f %6.2f %5.1f %5.1f %5.1f %5.1f %5.1f %s\n",x->direct,x->direct*100.0/g.direct,x->external,x->count,x->direct*1.0/x->count,x->n*1.0/x->count,x->branches*1.0/x->count,x->loads*1.0/x->count,x->stores*1.0/x->count,x->sub*100.0/x->count,x->calls*1.0/x->count,x->name);
}
int main(int argc,char** argv)
{
 FILE* f=fopen(argv[1],"r");
 if(!f)return 1;
 unsigned mode=argc>2?atoi(argv[2]):0;
 Rec r;
 const char* names=" iNsCXF         (){}[];,?:.>~   a==========|&b^&=n<<>>ss+-*/%!01";
 while(fread(&r,sizeof(r),1,f))
 {
   bump(&g,&r);
   uint8_t* k=r.kinds;
   const unsigned n=r.next-r.p;
   char shape[96]={};
   unsigned bins=0,member=0,call=0,paren=0,br=0,unary=0,bc=0,assign=0,other=0;
   for(unsigned j=0;j<n && j<64;++j)
   {
     unsigned a=k[j];
     shape[j]=(a<64?names[a]:'K');
     if(a==27||a==26)member++;
     else if(a==16){ if(j && k[j-1]==1)call++;else paren++; }
     else if(a==20)br++;
     else if(a==32)assign++;
     else if(a==43||a==44||a==25)bc++;
     else if(a>=32&&a<=60 && j && ((k[j-1]>=1&&k[j-1]<=7)||k[j-1]==21||k[j-1]==17))bins++;
     else if(a>=45&&a<=63)unary++;
     else if(a>=64||a==5||a==6)other++;
     if(mode==4)
     {
       if(a==26||a==27)shape[j]='.';
       if(a>=45&&a<=60)shape[j]='#';
       if(a==2)shape[j]='i';
     }
   }
   if(mode==1)sprintf(shape,"n%u",n<13?n:13);
   if(mode==2)sprintf(shape,"%c%c%c%c%c%c%c%c%c",call?'c':'-',paren?'p':'-',br?'[':'-',member?'.':'-',assign?'a':'-',bc?'?':'-',unary?'u':'-',bins?bins==1?'b':'B':'-',other?'K':'-');
   if(mode==3)sprintf(shape,"caller_%lx",r.caller);
   if(mode==5)sprintf(shape,"%s",call?"call":br?"index":other?"other":bc?"logic":paren?"paren":unary?"unary":assign&&bins?"a+b":assign?"assign":bins>1?"multi":bins?"binary":member?"member":"leaf");
   if(mode==6)sprintf(shape,"%08x",r.d);
   if(mode==7)sprintf(shape,"%.2s",n>=2? (char[3]){shape[0],shape[1],0}:(char[3]){shape[0],0});
   add(&r,shape);
 }
 fclose(f);
 qsort(m,131072,sizeof(Total),by);
 puts("     self    pct      other   count   insn tokens   br    ld     st     sub calls class");
 strcpy(g.name,"total");out(&g);
 for(size_t i=0;m[i].count;i++)out(&m[i]);
 return 0;
}
