#include "data.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
extern const char *const messages[];
int main(int argc, char **argv)
{
    if (argc!=2) { return 2; }
    unsigned distinct=!strcmp(argv[1],"repeated")?64u:rows;
    unsigned colliding=!strcmp(argv[1],"colliding");
    uint64_t sum=0;
    for (unsigned i=0;i<rows;++i) {
        for (unsigned j=0;j<=width;++j) {
            unsigned expected=j==width ? 0 : colliding && j>=84 && j<92 ? 'x' : value(i%distinct,j);
            unsigned actual=(unsigned char)messages[i][j];
            if (actual!=expected) { return 1; }
            sum=sum*UINT64_C(31)+actual;
        }
    }
    printf("%u objects, %u bytes checked, checksum=%016" PRIx64 "\n",rows,rows*(width+1u),sum);
    return 0;
}
