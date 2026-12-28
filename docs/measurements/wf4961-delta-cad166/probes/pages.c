// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See Buster's licensing terms.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

static const char* const project[] = {"sqlite3","lua33","musl1336","ctest220","raddbg","radbin","lnk"};
static const int units[] = {1,33,1336,220,1,1,1};
static const char* const metadata[] = {
    "magic","tier","slab_pages","ranges","floor","used","tokens","ids","macros","symbols","headers",
    "engine_B","params","hide","flat","text","ro","rw","ok","resident","misc","overflow"
};
static const char* const buffers[] = {
    "semi","right_brace","top_end","amp","comma","right_paren","p0","line_idx","line_off",
    "length","depth","kind","data"
};
static char names[2048][96];
static uint32_t rows[3186][2048];
static uint32_t used[2048];

int main(int argc, char** argv)
{
    FILE* src = argc == 2 ? fopen(argv[1], "r") : NULL;
    int bad = !src;
    if (src)
    {
        char line[2048];
        for (int i=1;i<2048 && fgets(line,sizeof(line),src);++i)
        {
            if (strstr(line,"wf_slab_alloc("))
            {
                char* begin = strstr(line,"eng->");
                char* end = strstr(line," = ");
                if (begin && end && end>begin && end-begin<80)
                {
                    snprintf(names[i],sizeof(names[i]),"%d_%.*s",i,(int)(end-begin-5),begin+5);
                }
            }
        }
        fclose(src);
    }
    for (unsigned i=0;i<sizeof(metadata)/sizeof(*metadata);++i)
    {
        snprintf(names[i],sizeof(names[i]),"%s",metadata[i]);
        used[i] = 1u;
    }
    for (unsigned i=0;i<sizeof(buffers)/sizeof(*buffers);++i)
    {
        snprintf(names[i+64],sizeof(names[0]),"tile_%s",buffers[i]);
    }
    for (int i=0;i<3186 && !bad;++i)
    {
        bad = fread(rows[i],sizeof(rows[i]),1,stdin)!=1 || rows[i][0] != 4961u || rows[i][18]!=1u || rows[i][3]>=320u;
        uint64_t tally = 0u;
        for (unsigned k=0;k<2048;++k)
        {
            used[k] |= rows[i][k];
            if (k>=20) tally+=rows[i][k];
        }
        bad |= tally != rows[i][19];
    }
    if (!bad && getchar()==EOF)
    {
        printf("project\tpass\tunit");
        for (unsigned k=1;k<2048;++k)
        {
            if (used[k] && names[k][0]) printf("\t%s",names[k]);
            else if (used[k]) printf("\tline_%u",k);
        }
        puts("");
        unsigned r = 0u;
        for (unsigned j=0;j<7;++j)
        {
            for (int t=0;t<2;++t)
            {
                for (int u=0;u<units[j];++u)
                {
                    printf("%s\t%d\t%d",project[j],t,u);
                    for (unsigned k=1;k<2048;++k)
                    {
                        if (used[k]) printf("\t%u",rows[r][k]);
                    }
                    puts("");
                    ++r;
                }
            }
        }
    }
    else
    {
        bad = 1;
    }
    return bad;
}
