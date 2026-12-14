#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#if SQLITE_CLIENT
#include "sqlite3.h"
#else
char *umaxtostr(uintmax_t n,char *buf);
#endif
enum { entries=2048, rounds=128 };
int main(void)
{
    uint64_t state=UINT64_C(0x83d7b1a4171e395d), sum=0;
    uint64_t numbers[entries]; char expected[entries][32];
    for (unsigned j=0;j<entries;++j) {
        state ^= state<<13; state ^= state>>7; state ^= state<<17;
        uint64_t n=state;
        if (j%4==0) { n%=100000; }
        if (j%4==1) { n%=UINT64_C(10000000000); }
        if (j%31==0) { n=UINT64_MAX-(j/31); }
        if (j==0) { n=0; }
        numbers[j]=n;
        int len=snprintf(expected[j],32,"%" PRIu64,n);
        if (len<=0||len>=32) { return 2; }
    }
    for (unsigned r=0;r<rounds;++r) {
        for (unsigned i=0;i<entries;++i) {
            unsigned j=(i*677u+r*3u)&(entries-1);
            char storage[48];
#if SQLITE_CLIENT
            const char *out=sqlite3_snprintf((int)sizeof(storage),storage,"%llu",(unsigned long long)numbers[j]);
#else
            const char *out=umaxtostr(numbers[j],storage);
#endif
            if (!out || strcmp(out,expected[j])) { return 1; }
            sum+=((unsigned char)out[0]+1u)*(uint64_t)(j+1);
        }
    }
    printf("%u verified decimal strings, checksum=%" PRIu64 "\n",entries*rounds,sum);
    return 0;
}
