#ifndef BUSTER_RECIPROCAL_MEASUREMENT_DIVISORS_H
#define BUSTER_RECIPROCAL_MEASUREMENT_DIVISORS_H
#include <stdint.h>
enum { divisor_count=384 };
static uint64_t divisor_at(unsigned i,unsigned bits)
{
    uint64_t mask=bits==32?UINT32_MAX:UINT64_MAX;
    static const uint64_t fixed[]={3,5,7,9,10,11,13,14,17,21,28,31,37,42,49,56,63,65,85,99,100,127,
       128,129,255,256,257,3600,65535,65536,65537,1000000000,1000000007,0x7fffffff,0x80000000,
       0x80000001,0xfffffffb,0xffffffff,UINT64_C(0x7fffffffffffffff),UINT64_C(0x8000000000000000),
       UINT64_C(0x8000000000000001),UINT64_C(0xffffffffffffffc5),UINT64_MAX,1,2,4,8,16};
    uint64_t d;
    if (i<sizeof(fixed)/sizeof(fixed[0])) { d=fixed[i]; }
    else if (i<190) {
        unsigned j=i-48,shift=(j/3)%(bits-1)+1;
        d=(UINT64_C(1)<<shift)+(uint64_t)(int)((int)(j%3)-1);
    } else {
        d=(uint64_t)i*UINT64_C(0x9e3779b97f4a7c15);
        d ^= d>>30; d*=UINT64_C(0xbf58476d1ce4e5b9); d^=d>>27;
        if (i%5==0) { d=((d&0xffffu)|3u)<<((i/5)%8); }
    }
    d&=mask;
    return d?d:3;
}
#endif
