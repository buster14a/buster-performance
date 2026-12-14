#define _GNU_SOURCE
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
struct kernel { unsigned width; int displacement; void (*apply)(unsigned char *,const unsigned char *,const unsigned char *); };
extern const struct kernel kernels[];
extern const unsigned count;
static unsigned char *mapping(size_t pg)
{
    unsigned char *p=mmap(NULL,11*pg,PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (p==MAP_FAILED || mprotect(p+5*pg,pg,PROT_READ|PROT_WRITE)) { exit(2); }
    return p+5*pg;
}
#define ABI(width) \
typedef unsigned long long V##width __attribute__((vector_size(width))); \
extern V##width wide##width(V##width,V##width,V##width,V##width,V##width,V##width,V##width,V##width); \
static int case##width(uint64_t *seed) { \
    V##width v[8],actual; uint64_t all[8][width/8],raw[width/8]; \
    for (unsigned j=0;j<8;++j) for (unsigned i=0;i<width/8;++i) { *seed=*seed*UINT64_C(6364136223846793005)+1; all[j][i]=*seed; } \
    memcpy(v,all,sizeof(v)); actual=wide##width(v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7]); memcpy(raw,&actual,sizeof(raw)); \
    for (unsigned i=0;i<width/8;++i) if(raw[i]!=(((all[0][i]^all[1][i])+(all[2][i]^all[3][i]))^((all[4][i]^all[5][i])+(all[6][i]^all[7][i])))) return 1; \
    return 0; }
ABI(16)
ABI(32)
ABI(64)
int main(void)
{
    size_t pg=(size_t)sysconf(_SC_PAGESIZE); if(pg<4096) {return 2;}
    unsigned char *a=mapping(pg),*b=mapping(pg),*out=mapping(pg);
    uint64_t tests=0,seed=UINT64_C(0x814386f32c689713);
    for (unsigned k=0;k<count;++k) for(unsigned edge=0;edge<2;++edge)
        for(unsigned off=0;off<64;++off) for(unsigned alias=0;alias<3;++alias) {
            const struct kernel *ker=kernels+k; unsigned w=ker->width;
            unsigned char *ap=a+(edge?pg-w-off:off), *bp=b+(edge?off:pg-w-off);
            unsigned char *dst=alias==1?ap:alias==2?bp:out+(edge?pg-w-off:off);
            unsigned char expected[64];
            memset(out,0xdd,pg); memset(a,0xa7,pg); memset(b,0xb3,pg);
            for(unsigned j=0;j<w;++j) { ap[j]=(unsigned char)(43*k+7*j+off); bp[j]=(unsigned char)(19*j-k+edge); expected[j]=ap[j]^bp[j]; }
            ker->apply(dst,ap-ker->displacement,bp);
            unsigned char *page=alias==1?a:alias==2?b:out; int fill=alias==1?0xa7:alias==2?0xb3:0xdd;
            if(memcmp(dst,expected,w) || (dst!=page && dst[-1]!=fill) || (dst+w!=page+pg && dst[w]!=fill)) { printf("mismatch %u %d %u %u %u\n",w,ker->displacement,off,edge,alias); return 1; }
            ++tests;
        }
    uint64_t abi=0;
    for(unsigned i=0;i<8192;++i) { if(case16(&seed)||case32(&seed)||case64(&seed)) {return 1;} abi+=3; }
    printf("%" PRIu64 " guarded vector calls across %u functions, %" PRIu64 " eight-vector ABI calls\n",tests,count,abi);
    return 0;
}
