#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 2) return 1;
    const int kernels = strcmp(argv[1], "kernels") == 0;
    if (!kernels && strcmp(argv[1], "oracle") != 0) return 1;
    if (kernels) puts("#include <xmmintrin.h>");
    puts("typedef unsigned int vector4 __attribute__((vector_size(16),aligned(1)));\n");
    for (unsigned int mask = 0; mask < 4096; mask++)
    {
        printf("void shuffle_%u(const vector4 *a, const vector4 *b, vector4 *out)", mask);
        if (kernels)
        {
            printf(" { *out = __builtin_shufflevector(*a, *b, %u,%u,%u,%u); }\n", mask & 7u, (mask >> 3) & 7u, (mask >> 6) & 7u, mask >> 9);
        }
        else puts(";");
    }
    if (!kernels)
    {
        puts("typedef void (*selector)(const vector4 *, const vector4 *, vector4 *);\nstatic const selector selectors[] = {");
        for (unsigned int mask = 0; mask < 4096; mask++) printf("    shuffle_%u,\n", mask);
        puts("};");
    }
    return 0;
}
