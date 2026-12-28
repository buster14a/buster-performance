// Inputs for buster#6582 and buster#6585. Write one source file on stdout.
// cc -O2 shape.c -o shape && ./shape vla 512 > vla.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv)
{
    const char* shape = argc > 1 ? argv[1] : "";
    const unsigned n = argc > 2 ? (unsigned)atoi(argv[2]) : 0;
    const unsigned option = argc > 3 ? (unsigned)atoi(argv[3]) : 65536;
    const int labels = argc < 5 || strcmp(argv[4], "control") != 0;
    int result = 0;
    if (n == 0 || n > 16384 || option > 200000)
    {
        result = 2;
    }
    else if (strcmp(shape, "vla") == 0)
    {
        puts("int f(int n){");
        for (unsigned i = 0; i < n; ++i)
        {
            printf("int a%u[n];\n", i);
        }
        for (unsigned i = 0; labels && i < n; ++i)
        {
            printf("L%u: ;\n", i);
        }
        puts("return n;}\nint main(void){return f(1)!=1;}");
    }
    else if (strcmp(shape, "long") == 0 || strcmp(shape, "back") == 0)
    {
        const int back = strcmp(shape, "back") == 0;
        puts("int f(int x){");
        if (labels)
        {
            puts("L: ;");
        }
        for (unsigned i = 0; i < n; ++i)
        {
            printf("int a%u[1024]={x};\n", i);
        }
        for (unsigned i = 0; i < option; ++i)
        {
            putchar(';');
            if (i % 80 == 79)
            {
                putchar('\n');
            }
        }
        if (back)
        {
            puts("\nif(x<0) { x=3; goto L; }");
        }
        printf("\nreturn a%u[0];}\nint main(void){return f(3)!=3;}\n", n - 1);
    }
    else if (strcmp(shape, "forward") == 0 || strcmp(shape, "exit") == 0 || strcmp(shape, "mixed") == 0)
    {
        const int lists = strcmp(shape, "forward") == 0;
        const int mixed = strcmp(shape, "mixed") == 0;
        puts("int f(int x){");
        if (lists)
        {
            for (unsigned i = 0; labels && i < n / 4; ++i)
            {
                printf("L%u: ;\n", i);
            }
            for (unsigned i = 0; i < n; ++i)
            {
                printf("int a%u[2]={x};\n", i);
            }
        }
        else
        {
            puts("int n=1;");
            for (unsigned i = 0; i < (mixed ? n : 1); ++i)
            {
                printf("int a%u[%s];\n", i, labels ? "n" : "1");
            }
        }
        for (unsigned i = 0; i < n; ++i)
        {
            if (mixed)
            {
                printf("if (x == %u) goto L%u;\n", i, i);
            }
            else
            {
                printf("if (x == %u) goto done;\n", i);
            }
        }
        puts("x=2;");
        for (unsigned i = 0; mixed && i < n; ++i)
        {
            printf("L%u: ;\n", i);
        }
        puts(mixed ? "return x;}" : "done: return x;}");
        puts("int main(void){return f(0)!=0 || f(-1)!=2;}");
    }
    else
    {
        result = 2;
    }
    return result;
}
