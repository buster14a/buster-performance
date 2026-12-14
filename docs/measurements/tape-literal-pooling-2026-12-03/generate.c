#include "data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv)
{
    if (argc!=2) { return 2; }
    unsigned distinct=!strcmp(argv[1],"repeated")?64u:rows;
    unsigned colliding=!strcmp(argv[1],"colliding");
    if (distinct==rows && !colliding && strcmp(argv[1],"unique")) { return 2; }
    puts("const char *const messages[] = {");
    for (unsigned i=0;i<rows;++i) {
        unsigned id=i%distinct;
        putchar('"');
        for (unsigned j=0;j<width;++j) {
            unsigned c=colliding && j>=84 && j<92 ? 'x' : value(id,j);
            if ((i&3u)==1u && j==49u) { fputs("\" \"",stdout); }
            if (!c || ((i&3u)==2u && j==15u)) { printf("\\%03o",c); }
            else { putchar((int)c); }
        }
        puts("\",");
    }
    puts("};");
    return ferror(stdout)!=0;
}
