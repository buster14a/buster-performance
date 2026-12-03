#include <stdint.h>
#include <stdio.h>
typedef unsigned __int128 U;
unsigned block_run(U, U, unsigned long);
static uint64_t next(uint64_t *s)
{
    *s ^= *s<<13; *s ^= *s>>7; *s ^= *s<<17;
    return *s;
}
int main(void)
{
    uint64_t state = UINT64_C(0xd3e72612e03019c3);
    unsigned failed=0;
    for (unsigned i=0; i<4096; ++i) {
        uint64_t al=next(&state), ah=next(&state), bl=next(&state), bh=next(&state);
        unsigned bad=block_run((U)ah<<64|al,(U)bh<<64|bl,(i+1)*7UL);
        failed |= bad;
    }
    printf("8192 aligned-record ABI checks, failing mask %#x\n",failed);
    return failed!=0;
}
