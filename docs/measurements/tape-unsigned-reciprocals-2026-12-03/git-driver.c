#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void encode_85(char *,const unsigned char *,int);
int error(const char *fmt,...) { (void)fmt; return -1; }
static const char alphabet[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&()*+-;<=>?@^_`{|}~";
int main(int argc,char **argv)
{
    if (argc!=2) { return 2; }
    enum { bytes=4096*20 };
    unsigned char *buf=malloc(bytes); char *expected=malloc(bytes*2), *actual=malloc(bytes*2);
    FILE *f=fopen(argv[1],"rb");
    if (!f || !buf || !expected || !actual || fread(buf,1,bytes,f)!=bytes || fclose(f)) { return 2; }
    for (unsigned i=0,k=0;i<bytes;i+=4,k+=5) {
        uint32_t n=(uint32_t)buf[i]<<24 | (uint32_t)buf[i+1]<<16 | (uint32_t)buf[i+2]<<8 | buf[i+3];
        for (unsigned j=5;j;--j) { expected[k+j-1]=alphabet[n%85u]; n/=85u; }
    }
    size_t encoded=bytes/4*5;
    expected[encoded]=0;
    uint64_t digest=0;
    for (unsigned r=0;r<16;++r) {
        encode_85(actual,buf,bytes);
        if (memcmp(actual,expected,encoded+1)) { return 1; }
        for (size_t i=0;i<encoded;i+=17u) { digest=digest*31u+(unsigned char)actual[i]; }
    }
    printf("%u encoded bytes verified, checksum=%016llx\n",(unsigned)(encoded*16u),(unsigned long long)digest);
    free(actual);free(expected);free(buf);return 0;
}
