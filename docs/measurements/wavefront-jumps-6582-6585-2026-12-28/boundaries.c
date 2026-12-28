// Additional grammar, diagnostic ordering and capture-reuse differentials. Run in an empty directory.
#include <stdio.h>
#include <stdlib.h>

static FILE* unit(void)
{
    static unsigned n;
    char path[40];
    snprintf(path, sizeof(path), "edge%04u.c", n++);
    FILE* out = fopen(path, "w");
    if (out == NULL)
    {
        perror(path);
        exit(1);
    }
    return out;
}

static void nested(void)
{
    static const char* const wrap[][2] = {
        { "if(k)", "else k++;" },
        { "for(int j=0;j<k;j++)", "" },
        { "do", "while(k--);" },
        { "while(k)", "" },
        { "switch(k) case 1:", "" },
        { "{", "}" },
        { "switch((k+1)) {case 1:", " default: break;}" },
        { "extra:", "" },
    };
    for (unsigned i = 0; i < 8; ++i)
    {
        for (unsigned j = 0; j < 8; ++j)
        {
            if (i == j && i == 7)
            {
                continue;
            }
            for (unsigned mode = 0; mode < 6; ++mode)
            {
                FILE* out = unit();
                fputs("int f(int k,int n){\n", out);
                if (mode == 0 || mode == 1)
                {
                    fprintf(out, "if(k==5)goto %s;\n", mode == 0 ? "in" : "after");
                }
                if (mode >= 4)
                {
                    fputs("switch(k){ case 0: ;\n", out);
                }
                fputs("for(int a[n],i=0;i<k;++i)\n", out);
                fprintf(out, "%s\n%s\n", wrap[i][0], wrap[j][0]);
                fprintf(out, "{\n%s in: a[0]=1; %s\n}\n", mode == 4 ? "case 3:" : "", mode == 3 ? "goto after;" : "");
                fprintf(out, "%s\n%s\n", wrap[j][1], wrap[i][1]);
                fprintf(out, "%s after: ;\n", mode == 5 ? "case 2:" : "");
                if (mode == 2)
                {
                    fputs("if(k<0)goto in;\n", out);
                }
                if (mode >= 4)
                {
                    fputs("}\n", out);
                }
                fputs("return k;}\n", out);
                fclose(out);
            }
        }
    }
}

static void clipping(void)
{
    static const char* const expr[] = {
        "int q = (%s);",
        "int q = %s;",
        "int q[2] = {%s, 0};",
        "if (%s) k++;",
        "for (;%s;) k++;",
        "if ((%s)) { k++; }",
        "k += 2*(%s);",
        "k += (%s), k--;",
        "k = k ? %s : 0;",
        "k += fact(%s, 1);",
        "int q = fact(1, %s);",
        "if (%s) tail: k++;",
    };
    static const char* const inner[] = {
        "({ int b[n]; if(k) goto L; b[0]=k; b[0]; })",
        "({ int b[n]; if(k) goto out; L0: ; 0; })",
        "({ if(k) goto L; 1; })",
        "({int b[n]; L0: ; if(k)goto L0; 0;})",
        "({ A: ; int b[2]={k}; if(k)goto A; 0; })",
        "({ int b[n]; switch(k){case 0: break;} 0; })",
        "({ void *p = &&L; if(k)goto *p; 1; })",
    };
    for (unsigned i = 0; i < sizeof(expr)/sizeof(expr[0]); ++i)
    {
        for (unsigned j = 0; j < sizeof(inner)/sizeof(inner[0]); ++j)
        {
            for (unsigned mode = 0; mode < 3; ++mode)
            {
                FILE* out = unit();
                fputs("int fact(int,int);\nint f(int k,int n){\n", out);
                fprintf(out, expr[i], inner[j]);
                if (mode == 0)
                {
                    fputs("\nL: k++;\nint a[n]; if(k<0)goto L;\n", out);
                }
                else if (mode == 1)
                {
                    fputs("\nif(k>0)goto L; int a[n]; L: a[0]=k;\n", out);
                }
                else
                {
                    fputs("\n{int a[n]; if(k<0)goto L;} L: ;\n", out);
                }
                fputs("out: return k; }\n", out);
                fclose(out);
            }
        }
    }
}

static void ordering(void)
{
    for (unsigned i = 0; i < 20; ++i)
    {
        FILE* out = unit();
        fputs("int f(int n,int k){\n", out);
        if (i & 1)
        {
            fputs("if (k) goto in;\n", out);
        }
        fputs("int a[n];\nin: ;\n", out);
        if (i & 2)
        {
            fputs("return unknown;\n", out);
        }
        fputs(i >= 8 && i < 12 ? "switch(k)\n" : i >= 4 ? "switch(k) case 1:\n" : "for (;k;)\n", out);
        for (unsigned j = 0; j < 513; ++j)
        {
            if (i >= 12 && j == 256)
            {
                fputs(i >= 16 ? "for(;k;)\n" : "switch(k) case 3:\n", out);
            }
            fputs("if(k)\n", out);
        }
        fputs("k--;return n;}\n", out);
        fclose(out);
    }
}

int main(void)
{
    nested();
    clipping();
    ordering();
    return 0;
}
