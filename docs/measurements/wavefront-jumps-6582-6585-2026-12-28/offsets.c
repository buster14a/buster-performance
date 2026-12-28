// Sweep all alignments of group boundaries, whole-array uses and labels through 64-token windows.
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    static const char* const forms[] = {
        "int a[n]; a[0]=7; if (k) goto done; a[0]=4; done: return a[0];",
        "again: ; int a[n]; a[0]=7; if (k-- > 0) goto again; return a[0];",
        "if(k) {int a[n]; a[0]=7; return a[0];} return 7;",
        "do {int a[n]; a[0]=7; if(k) return a[0];} while(k--); return 7;",
        "for(int i=0;i<k;++i) {int a[n]; a[0]=7; if(i)goto done;} done: return 7;",
        "switch(k) {case 1: {int a[n]; return sizeof(a) - 5;} default: return 7;}",
        "int a[n]; int (*p)[n] = &a; (*p)[0] = 7; return a[0];",
        "int a[n]; a[0]=7; return *(&a[0]);",
        "int a[n]; a[0]=7; return (*(&(a)))[0];",
        "int a[n]; a[0]=7; return (sizeof((a)) == 12 ? 7 : 0);",
        "int a[n]; return _Alignof(a)+3;",
        "int a[n]; a[0]=7; return ((a)[0]);",
        "int a[n]; a[0]=7; if (n && k) goto done; a[0]=4; done: return a[0];",
        "int x=3; int y=7; if (x & y) {int *q=&y; return *q;} return 0;",
        "int a[2] = {n}; int b[2] = {k}; int *p = &a[0]; return p[0]+b[0]+3;",
        "if(k) goto L; int a[2]={n}; L: return 7;",
        "static void *l[]={&&L}; int a[n]; a[0]=7; if(k)goto *l[0]; return 0; L: return a[0];",
        "int result=0; L: ; int a[2]={k}; result += a[0]; if(k-- > 0) goto L; return result + 6;",
    };
    for (unsigned j = 0; j < sizeof(forms)/sizeof(forms[0]); ++j)
    {
        char file[80];
        snprintf(file, sizeof(file), "run_shift_%02u.c", j);
        FILE* out = fopen(file,"w");
        if (out == NULL)
        {
            perror(file);
            exit(1);
        }
        for (unsigned i = 0; i < 64; ++i)
        {
            fprintf(out,"int f%u(int n,int k){", i);
            for (unsigned t = 0; t < i; ++t)
            {
                putc(';',out);
            }
            fprintf(out, "%s}\n", forms[j]);
        }
        fputs("int main(void){\n",out);
        for (unsigned i = 0; i < 64; ++i)
        {
            fprintf(out, "if(f%u(3,1)!=7)return %u;\n",i,i+1);
        }
        fputs("return 0;}\n", out);
        fclose(out);
    }
    return 0;
}
