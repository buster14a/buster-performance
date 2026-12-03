#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
int classify(unsigned);
enum { count=4096, passes=512 };
static unsigned input[count];
static unsigned answer(unsigned x)
{
    static const unsigned vowels[]={'a','e','i','o','u','y'};
    if (x>='0' && x<='9') return CONTROL?2+x-'0':2;
    for (unsigned i=0;i<6;++i) if (x==vowels[i]) return CONTROL?12+i:3;
    return x==0x1000?18:1;
}
int main(void)
{
    uint32_t r=0x82724f35u;
    uint64_t expected=0;
    static const unsigned palette[]={'3','8','9','7','0','o','u','y','a',0x1000,'A',0x61+64};
    for (unsigned i=0;i<count;++i) {
        r ^= r<<13; r ^= r>>17; r ^= r<<5;
        unsigned v=EARLY?'0':((r&3u)?palette[r%12]:(r>>9)&255);
        input[i]=v; expected+=answer(v);
    }
    uint64_t digest=0;
    for (unsigned rep=0;rep<passes;++rep) {
        uint64_t n=0;
        for (unsigned i=0;i<count;++i) n+=(unsigned)classify(input[i]);
        if (n!=expected) return 2;
        digest=digest*UINT64_C(1099511628211)+n;
    }
    printf("%016" PRIx64 "\n",digest);
    return 0;
}
