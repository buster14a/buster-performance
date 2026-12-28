// Differential and external-oracle source cases for buster#6582 and buster#6585.
// Run in an empty directory. ccneg is refused only by -O0 because of live pushes.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned generated;

static FILE* open_case(const char* role)
{
    char path[80];
    snprintf(path, sizeof(path), "%s_%04u.c", role, generated++);
    FILE* out = fopen(path, "w");
    if (out == NULL)
    {
        perror(path);
        exit(1);
    }
    return out;
}

// A target before, in or after the interval. Independently vary three possible sources.
// More than one label on either side keeps the range endpoints off tree boundaries.
static void scope_case(unsigned decl, unsigned where, unsigned sources)
{
    static const char* const declarations[] = {
        "int a[n];",
        "typedef int T[n];",
        "int (*p)[n];",
        "int a[n], b[n+1];",
    };
    const bool illegal = where == 1 && (sources & 5u) != 0;
    FILE* out = open_case(illegal ? "neg" : "ok");
    fputs("void f(int n, int k) {\nF0: F1: ;\n", out);
    if (where == 0)
    {
        fputs("target: ;\n", out);
    }
    if ((sources & 1u) != 0)
    {
        fputs("if (k == 1) goto target;\n", out);
    }
    fprintf(out, "{\n%s\nI0: ;\n", declarations[decl]);
    if ((sources & 2u) != 0)
    {
        fputs("if (k == 2) goto target;\n", out);
    }
    if (where == 1)
    {
        fputs("target: ;\n", out);
    }
    fputs("I1: I2: ;\nif (k == 3) goto I0;\n}\n", out);
    if ((sources & 4u) != 0)
    {
        fputs("if (k == 4) goto target;\n", out);
    }
    if (where == 2)
    {
        fputs("target: ;\n", out);
    }
    fputs("R0: ;\nif (k < 0) goto F1;\n}\n", out);
    fclose(out);
}

static void for_case(unsigned body, unsigned sources)
{
    static const char* const bodies[] = {
        "{ target: a[0] = i; }",
        "if (i) a[0] = i; else target: ;",
        "if (i) if (k) a[0] = 3; else a[0] = 2; else target: ;",
        "do if (i) a[0] = i; else target: ; while (0);",
        "switch (i) { case 0: a[0] = 3; break; default: target: ; }",
        "for (int j = 0; j < 1; ++j) target: a[0] = i;",
        "if (i) { switch (k) { case 0: break; } } else { target: ; }",
    };
    FILE* out = open_case(sources == 0 ? "ok" : "neg");
    fputs("void f(int n, int k) {\n", out);
    if ((sources & 1u) != 0)
    {
        fputs("if (k == 1) goto target;\n", out);
    }
    fprintf(out, "for (int a[n], b[n+1], i = 0; i < 2; ++i)\n%s\n", bodies[body]);
    if ((sources & 2u) != 0)
    {
        fputs("if (k == 2) goto target;\n", out);
    }
    fputs("out: ;\nif (k < 0) goto out;\n}\n", out);
    fclose(out);
}

static void switch_case(unsigned inner, unsigned outer)
{
    static const char* const bodies[] = {
        "switch (n) { case 0: break; default: ; }",
        "switch (n) case 0: ;",
        "if (k) switch (n) { case 0: break; } else k++;",
        "switch (n) if (k) { case 0: ; } else { default: ; }",
        "switch (n) switch (k) { case 0: ; }",
        "k += _Generic(k, long: 1, default: 3);",
        "k += _Generic(k, default: 3, long: 1);",
    };
    FILE* out = open_case(outer != 0 ? "neg" : "ok");
    fputs("void f(int n, int k) {\nswitch (k) {\ncase 7: {\nint a[n];\n", out);
    fprintf(out, "%s\n", bodies[inner]);
    fputs(outer == 2 ? "{ default: ; }\n" : outer == 1 ? "case 3: ;\n" : "", out);
    fputs("}\ncase 4: ;\n}\n}\n", out);
    fclose(out);
}

static void extra_cases(void)
{
    static const char* const good[] = {
        "void f(int n) { if (n) goto L; { int a[n]; int L = n; n = n ? L : 3; } L: ; }",
        "void f(int n) { if (n) goto L; { int a[n]; struct X { int L:3; }; } L: ; }",
        "void f(int n) { if (n) goto L; { int a[n]; typedef int L; n += _Generic(n,L:1,default:0); } L: ; }",
        "void f(int n) { if (n) goto L; { int a[n]; enum {L=2}; switch (n) { case 1 ? L : 3: ; } } L: ; }",
        "void f(int n) { int a[n]; static void* p[] = { &&L, &&R }; goto *p[n & 1]; L: ; R: ; }",
        "void f(int n) { static void* p[] = {&&L}; int a[n]; L: ; if(n) goto *p[0]; }",
        "void f(int n) { int a[n]; switch(n) {case 1: { int b[n]; switch(n) {case 2: ;} } default: ;} }",
        "void f(int n) { if (n) goto L; for (int a[n], i=0; i<1; ++i) if(i) a[0]=0; else a[0]=2; L: ; }",
        "int f(int n) { int a[n]; if(n) { int b[n]; goto end; } else { end: return n; } }",
        "int f(int n) { if (n) goto L; { int a[n]; return 2; } L: return 1; } int g(int n) { int a[n]; L: return n; }",
        "int f(int n) { return id(n)+({ goto *(n ? &&x : &&y); x: n=2; y: n; }); }",
        "int f(int n) { int r = id(n)+({ goto *(n ? &&x : &&y); 4; }); x: return 5; y: return 2; }",
        "int f(int n) { static void* t[] = {&&L}; static void* u[] = {&&R}; if(n) goto *t[0]; goto *u[0]; L: return 1; R: return 0; }",
        "int f(int n) { int a[n]; { int a[n+1]; goto x; } x: return n; }",
        "int f(int n) { int a[n]; int k = ({ int b[n]; if (n) goto done; 1; }); done: return n; }",
    };
    static const char* const bad[] = {
        "void f(int n) { goto missing; }",
        "void f(int n) { goto B; goto A; }",
        "void f(int n) { void *p = &&M; goto *p; }",
        "void f(int n) { A: ; A: ; }",
        "void f(int n) { if (n) goto L; int a[n]; L: ; L: ; }",
        "void f(int n) { if (n) goto L; int a[unknown]; L: ; }",
        "void f(int n) { goto L; int a[n]; if(n) goto L; L: ; }",
        "void f(int n) { int a[n]; { int b[n]; if(n) goto L; L: ; } goto L; }",
        "void f(int n) { goto L; int a[n]; switch(n) { case 1: L: ; } }",
        "void f(int n) { switch(n) for(int a[n],i=1; i; --i) if(n) a[0]=0; else case 1: ; }",
        "void f(int n) { switch(n) { case 0: ; typedef int T[n]; default: ; } }",
        "void f(int n) { switch(n) { case 0: ; int (*p)[n]; if(n) { case 1: ; } } }",
        "void f(int n) { static void* p[] = {&&L, &&R}; { int a[n]; L: ; goto *p[0]; } R: ; }",
        "void f(int n) { static void* p[] = {&&L, &&R}; L: ; int a[n]; R: ; goto *p[1]; }",
        "void f(int n) { static void* p[] = {&&L}; int a[n]; int x __attribute__((cleanup(h))) = 0; L: ; goto *p[0]; }",
        "int f(int n) { return id(n)+({ goto *(n ? &&x : &&y); x: n; }); y: return n; }",
        "int f(int n) { return id(n)+({ int k=id(1)+({ goto *(n ? &&x : &&y); x: 2; }); y: k; }); }",
        "void f(int n) { goto L; if(0) { int a[n]; L: ; } }",
        "void f(int n) { goto L; { int a[n]; if (n) L: ; } }",
        "void f(int n) { goto L; { int a[n]; do L: ; while(0); } }",
        "void f(int n) { goto L; { int a[n]; R: L: ; } }",
        "void f(int n) { goto L; { int a[n]; if (n) n++; else L: ; } }",
    };
    for (unsigned kind = 0; kind < 2; ++kind)
    {
        const unsigned n = kind ? sizeof(bad) / sizeof(*bad) : sizeof(good) / sizeof(*good);
        for (unsigned i = 0; i < n; ++i)
        {
            const bool live = kind != 0 && (i == 15 || i == 16);
            FILE* out = open_case(live ? "ccneg" : kind ? "neg" : "ok");
            fprintf(out, "void h(int*);\nint id(int);\n%s\n", kind ? bad[i] : good[i]);
            fclose(out);
        }
    }
}

int main(void)
{
    for (unsigned decl = 0; decl < 4; ++decl)
    {
        for (unsigned where = 0; where < 3; ++where)
        {
            for (unsigned sources = 0; sources < 8; ++sources)
            {
                scope_case(decl, where, sources);
            }
        }
    }
    for (unsigned body = 0; body < 7; ++body)
    {
        for (unsigned sources = 0; sources < 4; ++sources)
        {
            for_case(body, sources);
        }
        for (unsigned outer = 0; outer < 3; ++outer)
        {
            switch_case(body, outer);
        }
    }
    extra_cases();
    return 0;
}
