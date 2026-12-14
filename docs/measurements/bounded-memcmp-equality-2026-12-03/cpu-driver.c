#define _GNU_SOURCE
#include <sched.h>
#include <inttypes.h>
#include <stdio.h>

int affinity_equal(const cpu_set_t *, const cpu_set_t *);
enum { cpus=128, masks=1024, passes=1024 };
static cpu_set_t left[masks],right[masks];
int main(void)
{
    uint32_t r=UINT32_C(0x67980ced);
    uint64_t expected=0, digest=0;
    for (unsigned i=0;i<masks;i++) {
        CPU_ZERO(&left[i]);
        for (unsigned j=0;j<8;j++) {
            r^=r<<13; r^=r>>17; r^=r<<5;
            CPU_SET(r%cpus,&left[i]);
        }
        right[i]=left[i];
        if (i%3!=0) {
            unsigned n=FIRST?0:(r>>11)%cpus;
            if (CPU_ISSET(n,&left[i])) CPU_CLR(n,&right[i]); else CPU_SET(n,&right[i]);
        }
        int equal=1;
        for (unsigned j=0;j<cpus;j++) if (CPU_ISSET(j,&left[i])!=CPU_ISSET(j,&right[i])) equal=0;
        expected+=(unsigned)equal;
    }
    for (unsigned rep=0;rep<passes;rep++) {
        uint64_t count=0;
        for (unsigned j=0;j<masks;j++) {
            unsigned i=(j*73u+rep)&(masks-1);
            count+=(unsigned)affinity_equal(&left[i],&right[i]);
        }
        if (count!=expected) return 2;
        digest=digest*UINT64_C(1099511628211)+count;
    }
    printf("%016" PRIx64 "\n",digest);
    return 0;
}
