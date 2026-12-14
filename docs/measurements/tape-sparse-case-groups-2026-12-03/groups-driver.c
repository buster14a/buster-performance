#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
int group32(int);
int group64(unsigned long);
int boundaries(unsigned);
int nested(int,int);

static int check(uint64_t v)
{
    uint32_t w=(uint32_t)v;
    int32_t a=(int32_t)w;
    int g32=a==510?4:(a>=-8 && a<=-4)?5:(a==0||a==1||a==7||a==13||a==45||a==63)?6:a==-1000?7:8;
    uint64_t top=UINT64_C(1)<<63, delta=v-top;
    int g64=14;
    if (v==5) g64=10;
    if (delta==0||delta==1||delta==63||delta==31||delta==11||delta==9) g64=11;
    if (v>=UINT64_MAX-8 && v<=UINT64_MAX-3) g64=12;
    if (v>=top-3 && v<top) g64=13;
    int edge=0;
    if (w>=0x7ffffffeu && w<=0x80000000u) edge=15;
    if (w>=0xfffffffdu) edge=16;
    if (w>=1000 && w<=1320 && (w-1000)%64==0) edge=17;
    if (w==4) edge=22;
    if (w>=5 && w<=7) edge=(int)w;
    int n=a>=-30 && a<=-28 ? ((int)(v>>32)>=10 && (int)(v>>32)<=12 ? 2 : (int)(v>>32)==300 ? 4 : 7) : a==10000 ? 1 : 6;
    return group32(a)==g32 && group64(v)==g64 && boundaries(w)==edge && nested(a,(int)(v>>32))==n;
}

int main(void)
{
    static const uint64_t anchors[] = {0,UINT32_MAX,(UINT64_C(1)<<31),(UINT64_C(1)<<63),UINT64_MAX,1000,1320,(UINT64_C(11)<<32)};
    unsigned passed=0;
    for (unsigned a=0; a<sizeof(anchors)/sizeof(anchors[0]);++a) {
        for (int d=-1024;d<=1024;++d) {
            uint64_t v=anchors[a]+(uint64_t)(int64_t)d;
            if (!check(v)) { printf("mismatch %016" PRIx64 "\n",v); return 2; }
            ++passed;
        }
    }
    uint64_t r=UINT64_C(0xb7dbc2cf371ae1f5);
    for (unsigned i=0;i<131072;++i) {
        r ^= r<<13; r ^= r>>7; r ^= r<<17;
        if (!check(r)) return 3;
        ++passed;
    }
    printf("%u words, %u checked dispatches\n",passed,passed*4);
    return 0;
}
