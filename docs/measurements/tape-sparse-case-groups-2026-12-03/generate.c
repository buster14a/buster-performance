#include <inttypes.h>
#include <stdio.h>
#include "masks.h"
int main(void)
{
    for (unsigned f=0;f<mask_count;++f) {
        uint64_t start=origin(f), mask=selected(f);
        int narrow=(f%3==0);
        printf("static int fn%u(unsigned long arg) { switch (%sarg) {\n",f,narrow?"(unsigned)":"");
        /* This odd multiplier permutes [0, 64) and varies the source order independently of case values. */
        for (unsigned i=0;i<64;++i) {
            unsigned b=(i*(2*(f%32)+1)+f)%64;
            if (mask>>b&1) {
                uint64_t value=start+b;
                if (narrow) value=(uint32_t)value;
                printf("case 0x%" PRIx64 "ul: ",value);
            }
        }
        puts("return 1; case 0x5a5a5a5aul: return 2; default: return 3; } }");
    }
    puts("static int (*const funcs[])(unsigned long) = {");
    for (unsigned f=0;f<mask_count;++f) printf("fn%u,\n",f);
    puts("};\nint dispatch(unsigned f, unsigned long x) { return funcs[f](x); }");
    return 0;
}
