#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned long long XXH3_64bits_withSeed(const void *,size_t,unsigned long long);
static int series(const unsigned char *source,size_t size,const char *mode,FILE *gold,int make)
{
    const int large=strcmp(mode,"long")==0;
    const unsigned count=large?12:4096, rounds=large?1:16;
    uint64_t checksum=0,*want=calloc(count,sizeof(*want));
    if (!want || (!make && fread(want,sizeof(*want),count,gold)!=count)) { return 2; }
    for (unsigned j=0;j<rounds;++j) for (unsigned i=0;i<count;++i) {
        size_t offset=large ? i*13 : (uint64_t)i*929u%(size-240);
        size_t len=large ? size-offset : (i*157u)%241u;
        uint64_t seed=(i%3u)*UINT64_C(0x9e3779b97f4a7c15);
        uint64_t hash=XXH3_64bits_withSeed(source+offset,len,seed);
        if (make) { want[i]=hash; }
        else if (hash!=want[i]) { return 1; }
        checksum=checksum*31+hash;
    }
    if (make && fwrite(want,sizeof(*want),count,gold)!=count) { return 2; }
    free(want);
    printf("%u %s hashes verified, checksum=%016llx\n",count*rounds,mode,(unsigned long long)checksum);
    return 0;
}
int main(int argc,char **argv)
{
    if (argc!=5) { return 2; }
    FILE *in=fopen(argv[2],"rb");
    if (!in || fseek(in,0,SEEK_END)) { return 2; }
    long len=ftell(in); if (len<=240 || fseek(in,0,SEEK_SET)) { return 2; }
    unsigned char *data=malloc((size_t)len);
    if (!data || fread(data,1,(size_t)len,in)!=(size_t)len || fclose(in)) { return 2; }
    int make=strcmp(argv[4],"make")==0;
    FILE *gold=fopen(argv[3],make?"wb":"rb");
    if (!gold) { return 2; }
    int result=series(data,(size_t)len,argv[1],gold,make);
    free(data);return fclose(gold)?2:result;
}
