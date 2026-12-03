#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void uncased_identifiers(unsigned char *,const unsigned char *,const unsigned char *,const unsigned char *,const unsigned char *,unsigned);
int main(int argc,char **argv)
{
    enum { bytes=0x110000/8, rounds=96 };
    if (argc!=2) { return 2; }
    FILE *f=fopen(argv[1],"rb");
    unsigned char *data=malloc(5*bytes),*out=malloc(bytes+64);
    if (!f || !data || !out || fread(data,bytes,5,f)!=5 || fclose(f)) { return 2; }
    uint64_t sum=0;
    for (unsigned r=0;r<rounds;++r) {
        unsigned char *dst=out+(r&63);
        uncased_identifiers(dst,data,data+bytes,data+2*bytes,data+3*bytes,bytes);
        if (memcmp(dst,data+4*bytes,bytes)) { return 1; }
        sum=sum*31u+dst[(65537u*r)%bytes];
    }
    printf("%u Unicode bitmaps of %u code points, checksum=%016llx\n",rounds,8*bytes,(unsigned long long)sum);
    free(out);free(data);return 0;
}
