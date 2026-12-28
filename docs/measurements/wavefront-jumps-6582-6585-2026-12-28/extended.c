// Additional stress inputs for the jump index. Compile each with -std=gnu17.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void arrays(unsigned n)
{
    for (unsigned i = 0; i < n; ++i)
    {
        printf("int a%u[x];\n", i);
    }
}

static void labels(unsigned n)
{
    for (unsigned i = 0; i < n; ++i)
    {
        printf("L%u: ;\n", i);
    }
}

int main(int argc, char** argv)
{
    const char* const kind = argc > 1 ? argv[1] : "";
    const unsigned n = argc > 2 ? (unsigned)atoi(argv[2]) : 0;
    int status = 0;
    puts("int f(int x, int k) {");
    if (n == 0 || n > 512)
    {
        status = 1;
    }
    else if (strcmp(kind, "range") == 0)
    {
        puts("if (!x) goto out; {");
        arrays(n - 1);
        for (unsigned i = 0; i < n - 1; ++i)
        {
            printf("if (k == %u) goto L%u;\n", i, i);
        }
        labels(n - 1);
        puts("} out: ;");
    }
    else if (strcmp(kind, "escape") == 0)
    {
        puts("{");
        arrays(n);
        for (unsigned i = 0; i < n; ++i)
        {
            printf("if (k == %u) goto out;\n", i);
        }
        puts("} out: ;");
    }
    else if (strcmp(kind, "nested") == 0)
    {
        for (unsigned i = 0; i < n; ++i)
        {
            printf("for (int a%u[x], i%u = 0; i%u < 1; ++i%u)\n", i, i, i, i);
        }
        puts("if (k) goto out; else x++;\nout: ;");
    }
    else if (strcmp(kind, "switch") == 0)
    {
        arrays(n);
        for (unsigned i = 0; i < n; ++i)
        {
            printf("switch (k) { case %u: break; default: ; }\n", i);
        }
    }
    else if (strcmp(kind, "locals") == 0 || strcmp(kind, "shadow") == 0)
    {
        const int hide = strcmp(kind, "shadow") == 0;
        puts("switch(k) { case 0: ;");
        for (unsigned i = 0; i < n; ++i)
        {
            printf("int a%u = k;\n", i);
        }
        for (unsigned i = 1; i <= n; ++i)
        {
            printf("case %u: ;\n", i);
            if (hide)
            {
                puts("{ int a0 = k; switch(k) { case 1: ; int a1 = x; case 2: ; } }");
            }
        }
        puts("break; }");
    }
    else if (strcmp(kind, "braced") == 0 || strcmp(kind, "separate") == 0)
    {
        for (unsigned i = 0; i < n; ++i)
        {
            printf("int a%u = k;\n", i);
        }
        if (strcmp(kind, "braced") == 0)
        {
            puts("int value = ({");
            labels(n);
            puts("a0; }); if (value != k) return -1;");
        }
        else
        {
            for (unsigned i = 0; i < n; ++i)
            {
                printf("if (({ L%u: ; a%u; }) != k) return -1;\n", i, i);
            }
        }
    }
    else if (strcmp(kind, "computed") == 0)
    {
        puts("static void *const addrs[] = {");
        for (unsigned i = 0; i < n; ++i)
        {
            printf("&&L%u,\n", i);
        }
        puts("}; int a[x]; a[0] = x;");
        for (unsigned i = 0; i < n; ++i)
        {
            printf("if (k == %u) goto *addrs[%u];\n", i, i);
        }
        labels(n);
        puts("x = a[0];");
    }
    else if (strcmp(kind, "alias") == 0)
    {
        puts("struct S { int a, b; }; struct S* prev = 0; int pass = 0; int sum = 0;\n"
             "L: ; struct S value = {prev ? prev->b + x : 1, 7};\n"
             "prev = &value; sum = sum * 100 + value.a;");
        for (unsigned i = 0; i < 65537; ++i)
        {
            putchar(';');
        }
        puts("\nif (++pass < 3) goto L;\nif (sum != 10909) return -1;");
    }
    else
    {
        status = 2;
    }
    printf("return x; }\nint main(void) { return f(2, 1) != 2 || f(2, %u) != 2; }\n", n);
    return status;
}
