#include <zstd.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static void zstd_test_lcg(uint8_t* output, size_t count, uint32_t mask, uint32_t seed){uint32_t state = seed;for (size_t at = 0; at < count; at += 1){state = state * 1664525u + 1013904223u;output[at] = (uint8_t)((state >> 24) & mask);}}
// Every offset from 1 to 70 with match lengths from 3 to 72, after 0 to 6 literals, and a match that ends the output.
static void zstd_test_offsets(uint8_t* output, size_t count)
{
    uint32_t state = 77;
    size_t at = 0;
    for (; at < 70; at += 1)
    {
        state = state * 1664525u + 1013904223u;
        output[at] = (uint8_t)(state >> 24);
    }
    for (uint32_t round = 0; at < count; round += 1)
    {
        const size_t offset = 1 + round % 70;
        const size_t length = 3 + round * 13 % 70;
        const size_t literals = round % 7;
        for (size_t k = 0; k < literals && at < count; k += 1)
        {
            state = state * 1664525u + 1013904223u;
            output[at] = (uint8_t)(state >> 24);
            at += 1;
        }
        for (size_t k = 0; k < length && at < count; k += 1)
        {
            output[at] = output[at - offset];
            at += 1;
        }
    }
}

// A sequence whose offset, lengths and states take more than the 56 bits of a window: 8,000 literals before a match of 8,000 bytes that lies
// 200,000 back, each byte one of two.
static void zstd_test_far(uint8_t* output, size_t count)
{
    memset(output, 'z', count);
    zstd_test_lcg(output, 8000, 1, 21);
    zstd_test_lcg(output + 192000, 8000, 1, 22);
    memcpy(output + 200000, output, 8000);
}


static void emit(const char*n,const uint8_t*in,size_t c,int l){static uint8_t z[1<<20];size_t m=ZSTD_compress(z,sizeof z,in,c,l);printf("static const uint8_t %s[] = {",n);for(size_t i=0;i<m;i++)printf("%s%u,",i%16?" ":"\n    ",z[i]);printf("\n};\n\n");fprintf(stderr,"%s %zu\n",n,m);}
int main(void){uint8_t*b=malloc(210000);zstd_test_offsets(b,6000);emit("zstd_offsets",b,6000,9);zstd_test_far(b,208000);emit("zstd_far",b,208000,3);}
