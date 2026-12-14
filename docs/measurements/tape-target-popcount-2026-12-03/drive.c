#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { nwords=16384, repetitions=513 };
static unsigned long left[nwords], right[nwords];
#if WORK == 0
unsigned long cardinality(const unsigned long *, unsigned);
#elif WORK == 1
unsigned long count_intersection(const unsigned long *, const unsigned long *, unsigned);
#else
unsigned long word_sum(const unsigned long *, unsigned);
#endif

static unsigned nibble_count(uint64_t x)
{
    static const unsigned char nibble[] = {0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4};
    unsigned n=0;
    for (unsigned i=0;i<16;++i) { n+=nibble[x&15]; x>>=4; }
    return n;
}

int main(void)
{
    uint64_t rng=UINT64_C(0x89a4316578d6eea1);
    unsigned long expected=0;
    for (unsigned i=0;i<nwords;++i) {
        rng^=rng<<13; rng^=rng>>7; rng^=rng<<17;
        left[i]=rng;
        rng^=rng<<13; rng^=rng>>7; rng^=rng<<17;
        right[i]=rng;
#if WORK == 0
        expected+=nibble_count(left[i]);
#elif WORK == 1
        expected+=nibble_count(left[i]&right[i]);
#else
        expected+=left[i];
#endif
    }
    uint64_t sum=0;
    for (unsigned rep=0;rep<repetitions;++rep) {
#if WORK == 0
        unsigned long value=cardinality(left,nwords);
#elif WORK == 1
        unsigned long value=count_intersection(left,right,nwords);
#else
        unsigned long value=word_sum(left,nwords);
#endif
        if (value!=expected) return 3;
        sum=sum*UINT64_C(1099511628211)+value;
    }
    printf("%016" PRIx64 "\n",sum);
    return 0;
}
