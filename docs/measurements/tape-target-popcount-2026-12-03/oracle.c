#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
int word32(unsigned);
int word64(unsigned long);
int wide64(unsigned long long);
int without(unsigned long);
int earlier(unsigned long);
int later(unsigned long);
static int bits(uint64_t x)
{
    static const unsigned char nibble[16] = {0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4};
    int n=0;
    for (unsigned k=0;k<16;++k) { n+=nibble[x&15]; x>>=4; }
    return n;
}
static int check(uint64_t x)
{
    int n=bits(x);
    return word32((unsigned)x)==bits((uint32_t)x) && word64(x)==n && wide64(x)==n &&
           without(x)==n && earlier(x)==n && later(x)==n;
}
int main(void)
{
    unsigned tests=0;
    for (unsigned n=0;n<65536;++n) {
        uint64_t v=(uint64_t)n | ((uint64_t)(n^0x5a5a)<<16) | ((uint64_t)(n^0x8ad2)<<32) | ((uint64_t)n<<48);
        if (!check(v)) return 2;
        ++tests;
    }
    uint64_t rng=UINT64_C(0x98e34ad3156789ef);
    for (unsigned i=0;i<16384;++i) {
        rng^=rng<<13; rng^=rng>>7; rng^=rng<<17;
        if (!check(rng)) return 3;
        ++tests;
    }
    for (unsigned i=0;i<64;++i) {
        uint64_t one=UINT64_C(1)<<i;
        if (!check(one)||!check(~one)) return 4;
        tests+=2;
    }
    if (!check(0)||!check(UINT64_MAX)) return 5;
    printf("%u words, %u verified calls\n",tests+2,6*(tests+2));
    return 0;
}
