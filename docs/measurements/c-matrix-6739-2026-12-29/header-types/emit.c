// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Make compile-only declaration and preprocessor controls for the pinned header lists.
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void demand(int yes, const char *why)
{
    if (!yes) {
        fprintf(stderr, "header control: %s\n", why);
        exit(1);
    }
}

static int group(const char *sig)
{
    if (strstr(sig, "__bf16") || strstr(sig, "128bh") || strstr(sig, "256bh") ||
        strstr(sig, "512bh")) return 2;
    if (strstr(sig, "_Float16") || strstr(sig, "128h") || strstr(sig, "256h") ||
        strstr(sig, "512h")) return 1;
    if (strstr(sig, "_tile")) return 3;
    return 0;
}

static void identifier(const char *name)
{
    demand(isalpha((unsigned char)*name) || *name == '_', name);
    for (const char *p=name; *p; ++p)
        demand(isalnum((unsigned char)*p) || *p == '_', name);
}

int main(int argc, char **argv)
{
    demand(argc==5,"pass mode, group, first and last");
    int kind = atoi(argv[1]);
    int g = atoi(argv[2]);
    int first = atoi(argv[3]);
    int last = atoi(argv[4]);
    demand(kind>=0 && kind<=4 && first>=1 && first<=last, "bounds");
    FILE *keys = fopen("keys","w");
    demand(keys!=NULL,"keys");
    puts("#include <x86intrin.h>\n#include <cpuid.h>\nunsigned char probe_bytes[] = { 97,");
    char line[8192];
    int row=0, count=0;
    while (fgets(line,sizeof line,stdin)) {
        ++row;
        if (row==1) continue;
        demand(strchr(line,'\n')!=NULL,"line truncated");
        line[strcspn(line,"\r\n")]=0;
        char *name=strtok(line,"\t"), *form=strtok(NULL,"\t");
        demand(name && form,"bad header row");
        identifier(name);
        char *sig=NULL;
        if (kind) {
            if (strcmp(form,"function")) continue;
            char *file=strtok(NULL,"\t");
            sig=strtok(NULL,"\t");
            demand(file && sig && !strtok(NULL,"\t"),name);
            if (group(sig)!=g) continue;
        }
        ++count;
        if (count<first || count>last) continue;
        fprintf(keys,"%d\t%d\t%s\n",count,row,name);
        if (!kind)
            printf("#ifdef %s\n1,\n#else\n0,\n#endif\n",name);
        else if (kind==1)
            printf("sizeof(&(%s)) == sizeof(void (*)(void)),\n", name);
        else if (kind==2 || kind==4) {
            if (kind==4) {
                printf("sizeof(&(%s)) == sizeof(void (*)(void)),",name);
                printf("__builtin_types_compatible_p(__typeof__(%s), %s),",name,sig);
            }
            char *op=strchr(sig,'(');
            demand(op!=NULL && !strchr(op+1,'('),sig);
            *op=0;
            printf("_Generic(&(%s), %s(*)(%s:1,default:0),\n",name,sig,op+1);
        } else
            printf("__builtin_types_compatible_p(__typeof__(%s), %s),\n",name,sig);
    }
    puts("98 };");
    demand(count>=last,"outside group");
    demand(!ferror(stdin) && !fclose(keys) && !fclose(stdout),"input or output");
    return 0;
}
