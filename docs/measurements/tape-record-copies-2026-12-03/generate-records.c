#include <stdio.h>
#include <string.h>

int main(int argc, char** argv)
{
    int status = 1;
    if (argc == 2 && strcmp(argv[1], "kernels") == 0)
    {
        for (unsigned n = 1; n <= 80; n += 1)
        {
            printf("struct R%u { unsigned char bytes[%u]; };\n", n, n);
            printf("void copy_%u(void *out, const void *in) { *(struct R%u *)out = *(const struct R%u *)in; }\n", n, n, n);
        }
        status = 0;
    }
    else if (argc == 2 && strcmp(argv[1], "table") == 0)
    {
        for (unsigned n = 1; n <= 80; n += 1) printf("void copy_%u(void *, const void *);\n", n);
        puts("static void (*const copies[])(void *, const void *) = {");
        for (unsigned n = 1; n <= 80; n += 1) printf("    copy_%u,\n", n);
        puts("};");
        status = 0;
    }
    return status;
}
