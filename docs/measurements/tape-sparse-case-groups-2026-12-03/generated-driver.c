#include <inttypes.h>
#include <stdio.h>
#include "masks.h"
int dispatch(unsigned,unsigned long);
static int expected(unsigned f,uint64_t value)
{
    uint64_t base=origin(f),d=value-base;
    if (f%3==0) { value=(uint32_t)value; d=(uint32_t)(value-(uint32_t)base); }
    return d<64 && ((selected(f)>>d)&1u) ? 1 : value==UINT64_C(0x5a5a5a5a) ? 2 : 3;
}
int main(void)
{
    uint64_t state=UINT64_C(0x691b487f1f2209d5); unsigned calls=0;
    for (unsigned f=0;f<mask_count;++f) {
        for (int k=-129;k<=192;++k) {
            uint64_t v=origin(f)+(uint64_t)(int64_t)k;
            uint64_t cases[]={v,v+(UINT64_C(1)<<32),v-(UINT64_C(1)<<32),v^UINT64_C(0x8000000000000000)};
            for (unsigned j=0;j<4;++j) {
                if (dispatch(f,cases[j])!=expected(f,cases[j])) return 2;
                ++calls;
            }
        }
        if (dispatch(f,UINT64_C(0x5a5a5a5a))!=2) return 3;
        ++calls;
        for (unsigned k=0;k<1024;++k) {
            state^=state<<13;state^=state>>7;state^=state<<17;
            if (dispatch(f,state)!=expected(f,state)) return 4;
            ++calls;
        }
    }
    printf("%u functions, %u checked dispatches\n",mask_count,calls);
    return 0;
}
