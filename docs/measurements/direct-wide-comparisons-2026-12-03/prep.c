#include "range.h"
#include <arpa/inet.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare_words(Wide a, Wide b)
{
    uint64_t ah = (uint64_t)(a >> 64), bh = (uint64_t)(b >> 64);
    uint64_t al = (uint64_t)a, bl = (uint64_t)b;
    if (ah != bh) { return ah < bh ? -1 : 1; }
    return (al > bl) - (al < bl);
}
static int compare_range(const void *pa, const void *pb)
{
    const struct Range *a = pa, *b = pb;
    int cmp = compare_words(a->first, b->first);
    return cmp ? cmp : compare_words(b->last, a->last);
}
static unsigned reference(const struct Range *ranges, unsigned count, Wide key)
{
    unsigned lo = 0, hi = count;
    while (lo != hi) {
        unsigned m = lo + (hi-lo)/2;
        if (compare_words(key, ranges[m].first) < 0) { hi=m; }
        else if (compare_words(key, ranges[m].last) > 0) { lo=m+1; }
        else { return m+1; }
    }
    return 0;
}
static uint64_t next(uint64_t *state)
{
    *state ^= *state<<13; *state ^= *state>>7; *state ^= *state<<17;
    return *state;
}
int main(int argc, char **argv)
{
    if (argc!=2) { return 2; }
    struct Range *ranges = calloc(65536,sizeof(*ranges));
    uint64_t rng=UINT64_C(0x5672d19bc8ff842d);
    if (!ranges) { return 2; }
    unsigned count=0;
    char line[2048];
    while (fgets(line,sizeof(line),stdin)) {
        char reg[64],country[32],type[32],start[128],status[32];
        unsigned prefix, date;
        if (sscanf(line,"%63[^|]|%31[^|]|%31[^|]|%127[^|]|%u|%u|%31[^|\r\n]",reg,country,type,start,&prefix,&date,status)!=7 ||
            strcmp(type,"ipv6") || (strcmp(status,"allocated") && strcmp(status,"assigned"))) { continue; }
        unsigned char addr[16];
        if (inet_pton(AF_INET6,start,addr)!=1 || prefix==0 || prefix>128 || count>=65536) { return 2; }
        Wide first=0;
        for (unsigned i=0;i<16;++i) { first=first<<8|addr[i]; }
        Wide mask=prefix == 128 ? 0 : ~(Wide)0 >> prefix;
        if (first & mask) { return 2; }
        ranges[count++]=(struct Range){first,first|mask};
    }
    unsigned selected=0;
    qsort(ranges,count,sizeof(*ranges),compare_range);
    for (unsigned i=0;i<count;++i) {
        if (selected && compare_words(ranges[i].first,ranges[selected-1].last)<=0) {
            if (compare_words(ranges[i].last,ranges[selected-1].last)>0) { return 2; }
            continue;
        }
        ranges[selected++]=ranges[i];
    }
    if (!selected) { return 2; }
    unsigned n=selected*8u;
    struct Query *queries=calloc(n,sizeof(*queries));
    if (!queries) { return 2; }
    for (unsigned i=0;i<selected;++i) {
        Wide a=ranges[i].first,b=ranges[i].last;
        uint64_t high=next(&rng), low=next(&rng);
        Wide random=(Wide)high<<64|low;
        Wide keys[8]={a,b,a+(b-a)/2,a-1,b+1,a+(random&(b-a)),random,(a&(~(Wide)0<<64)) | low};
        for (unsigned j=0;j<8;++j) { queries[i*8+j]=(struct Query){ .value=keys[j], .expected=reference(ranges,selected,keys[j]) }; }
    }
    unsigned matches=0;
    for (unsigned i=n-1;i>0;--i) {
        unsigned j=(unsigned)(next(&rng)%(i+1));
        struct Query q=queries[i]; queries[i]=queries[j]; queries[j]=q;
    }
    for (unsigned i=0;i<n;++i) { matches += queries[i].expected!=0; }
    FILE *out=fopen(argv[1],"wb");
    if (!out || fwrite(&selected,4,1,out)!=1 || fwrite(&n,4,1,out)!=1 ||
        fwrite(ranges,sizeof(*ranges),selected,out)!=selected || fwrite(queries,sizeof(*queries),n,out)!=n || fclose(out)) { return 2; }
    printf("%u source rows, %u disjoint ranges, %u queries, %u hits\n",count,selected,n,matches);
    free(queries); free(ranges);
    return 0;
}
