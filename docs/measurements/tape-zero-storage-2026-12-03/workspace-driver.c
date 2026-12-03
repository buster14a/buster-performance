#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#ifndef BLOCK_BYTES
#define BLOCK_BYTES 8388608u
#endif
extern unsigned char storage[BLOCK_BYTES];
unsigned long fill_and_fold(void);
int main(void)
{
    uint64_t initial=0, modified=0;
    for (unsigned i=0; i<BLOCK_BYTES; ++i) {
        unsigned char first = (STYLE==1 && i+1==BLOCK_BYTES) ? 7 : (STYLE==3 && i==BLOCK_BYTES/2) ? 5 : 0;
        if (storage[i]!=first) return 2;
        initial=initial*UINT64_C(1099511628211)+first;
        modified=modified*UINT64_C(1099511628211)+(unsigned char)(i*17u+41u);
    }
    if (fill_and_fold()!=initial || fill_and_fold()!=modified) return 3;
    printf("%u verified bytes, %016" PRIx64 " %016" PRIx64 "\n", BLOCK_BYTES,initial,modified);
    return 0;
}
