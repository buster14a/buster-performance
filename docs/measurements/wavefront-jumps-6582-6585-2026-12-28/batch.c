// Alternate identical-length bodies with different jump destinations in one reader. Run in an empty directory.
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    FILE* const calls = fopen("main.c", "w");
    if (calls == NULL)
    {
        perror("main.c");
        exit(1);
    }
    for (unsigned i = 0; i < 260; ++i)
    {
        fprintf(calls, "int f%03u(int);\n", i);
    }
    fputs("int main(void) {\n", calls);
    for (unsigned i = 0; i < 260; ++i)
    {
        char file[80];
        snprintf(file, sizeof(file), "f%03u.c", i);
        FILE* const out = fopen(file, "w");
        if (out == NULL)
        {
            perror(file);
            exit(1);
        }
        const unsigned k = i % 10;
        fprintf(out, "int f%03u(int n) {\n", i);
        if (k < 6)
        {
            if (k >= 2 && k < 4)
            {
                fputs("static void *const target[] = { &&L, &&R };\n",out);
            }
            if (k >= 4)
            {
                fputs("int a[n]; a[0]=n; n=a[0];\n", out);
            }
            fputs("struct S {int x,y;}; struct S *last=0; int pass=0, sum=0;\n"
                  "L: ; struct S value = {last ? last->y+n : 1, 7};\n"
                  "last=&value; sum=100*sum+value.x;\n"
                  "if (++pass < 2) goto ", out);
            if (k >= 2 && k < 4)
            {
                fprintf(out, "*target[%u]", k&1u);
            }
            else
            {
                fputs(k&1u ? "R" : "L", out);
            }
            fputs("; R: return sum; }\n",out);
            fprintf(calls,"if (f%03u(2)!=%u) return %u;\n", i, k&1u ? 1 : 109, k+1);
        }
        else
        {
            fputs("int sum=0; if (!n) goto R;\n"
                  "{ int a[n]; a[0]=n; if (n>0) goto ",out);
            fputs(k&1u ? "R" : "L", out);
            fputs("; L: sum=a[0]; }\nR: return sum; }\n",out);
            fprintf(calls,"if (f%03u(2)!=%u) return %u;\n", i, k&1u ? 0 : 2, k+1);
        }
        fclose(out);
    }
    fputs("return 0;}\n",calls);
    fclose(calls);
    return 0;
}
