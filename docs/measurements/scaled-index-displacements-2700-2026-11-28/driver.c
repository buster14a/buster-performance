#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define DECL(s) extern uint64_t d##s(uint64_t); extern uint64_t b##s(uint64_t,uint64_t);
DECL(2) DECL(4) DECL(8)
int main(void) {
    uint64_t h=0;
    uint64_t state=UINT64_C(0x74decaf11789a);
    for (unsigned i=0;i<100000;i++) {
        state^=state<<13;state^=state>>7;state^=state<<17;
        uint64_t x=state,y=~state;
        if(d2(x)!=x*2+12||d4(x)!=x*4+12||d8(x)!=x*8+12||b2(x,y)!=x+y*2+12||b4(x,y)!=x+y*4+12||b8(x,y)!=x+y*8+12)return 1;
        h+=d8(x)^b2(x,y);
    }
    printf("%016llx\n",(unsigned long long)h);
    return 0;
}
