#include "range.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc!=3) { return 2; }
    FILE *in=fopen(argv[1],"rb");
    unsigned n=0,k=0;
    if (!in || fread(&n,4,1,in)!=1 || fread(&k,4,1,in)!=1 || !n || !k) { return 2; }
    struct Range *ranges=calloc(n,sizeof(*ranges));
    struct Query *queries=calloc(k,sizeof(*queries));
    if (!ranges || !queries || fread(ranges,sizeof(*ranges),n,in)!=n || fread(queries,sizeof(*queries),k,in)!=k || fclose(in)) { return 2; }
    uint64_t checksum=0;
    unsigned bad=0;
    if (!strcmp(argv[2],"lookup")) {
        for (unsigned i=0;i<k;++i) {
            unsigned v=find_range(ranges,n,queries[i].value);
            bad+=v!=queries[i].expected; checksum+=v;
        }
    } else if (!strcmp(argv[2],"active")) {
        unsigned zeros=0;
        for (unsigned i=0;i<n;i+=5) { ranges[i].first=0; ++zeros; }
        for (unsigned i=0;i<512;++i) {
            unsigned v=count_active(ranges,n);
            bad+=v!=n-zeros; checksum+=v;
        }
    } else { return 2; }
    printf("%s ranges=%u queries=%u checksum=%" PRIu64 " mismatches=%u\n",argv[2],n,k,checksum,bad);
    free(queries); free(ranges);
    return bad!=0;
}
