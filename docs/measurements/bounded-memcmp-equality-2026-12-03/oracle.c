#define _GNU_SOURCE
#include <sys/mman.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
typedef int (*fn)(const unsigned char *,const unsigned char *);
extern const fn equal[],swapped[],negated[],condition[],ordered[];
extern const unsigned widths[],width_count;
int effects(unsigned char *,unsigned char *);
int high(const unsigned char *,const unsigned char *);
int nonzero(const unsigned char *,const unsigned char *);
int truncated(const unsigned char *,const unsigned char *);
static uint64_t calls;
static unsigned char *region(size_t page) {
    unsigned char *area=mmap(NULL,3*page,PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (area==MAP_FAILED || mprotect(area+page,page,PROT_READ|PROT_WRITE)!=0) exit(90);
    return area+page;
}
static int sign(int x) { return (x>0)-(x<0); }
static int run(unsigned f, unsigned char *a, unsigned char *b,unsigned n)
{
    int diff=0;
    for (unsigned i=0;i<n;i++) if (a[i]!=b[i]) {diff=(int)a[i]-(int)b[i];break;}
    calls+=5;
    return equal[f](a,b)==(diff==0) && swapped[f](a,b)==(diff!=0) && negated[f](a,b)==(diff==0) &&
           condition[f](a,b)==(diff==0?19:71) && sign(ordered[f](a,b))==sign(diff);
}
int main(void)
{
    size_t page=(size_t)sysconf(_SC_PAGESIZE);
    unsigned char *aa=region(page), *bb=region(page);
    for (unsigned f=0;f<width_count;f++) {
        unsigned n=widths[f];
        for (unsigned k=0;k<64;k++) {
            unsigned i=k&7u,j=k>>3;
            size_t pa=i==0?page-n:(i==1?0:23u+i), pb=j==0?page-n:(j==1?0:31u+j);
            unsigned char *a=aa+pa,*b=bb+pb;
            for (unsigned mismatch=0;mismatch<=n;mismatch++) {
                for (unsigned x=0;x<n;x++) {
                    a[x]=(unsigned char)(x*37+k+13);
                    b[x]=(unsigned char)(x<mismatch?a[x]:x==mismatch?(a[x]^255u):(a[x]^128u));
                }
                if (!run(f,a,b,n) || !run(f,b,a,n) || !run(f,a,a,n)) {
                    fprintf(stderr,"width %u placement %u mismatch %u\n",n,k,mismatch); return 1;
                }
            }
        }
    }
    for (unsigned v=0;v<256;v++) {
        memset(aa,0,32); memset(bb,0,32); aa[16]=(unsigned char)v;
        if (!effects(aa,bb)||high(aa,bb)||nonzero(aa,bb)!=(v==1)||truncated(aa,bb)!=(v==0)) {fprintf(stderr,"value %u effects %d high %d one %d truncated %d\n",v,effects(aa,bb),high(aa,bb),nonzero(aa,bb),truncated(aa,bb)); return 2;}
        calls+=4;
    }
    printf("%llu checked calls across %u widths\n",(unsigned long long)calls,width_count);
    return 0;
}
