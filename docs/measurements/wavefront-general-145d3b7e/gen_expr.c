// Generate ordinary integer arithmetic and an independent driver for all results.
// Usage: gen_expr 1|8|0 > input.c 2> harness.c
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    const unsigned group = argc == 2 ? (unsigned)atoi(argv[1]) : 0u;
    fprintf(stderr, "#include <stdio.h>\n");
    for (unsigned i = 0u; i < 8192u; ++i)
    {
        const unsigned row = group == 0u ? i / 8u : i / group;
        // The collision cases preserve the sum of all operands while
        // varying literal order, parameter bindings and destinations.
        const unsigned mode = group == 0u ? i % 8u : 0u;
        const unsigned a = 10000u + (mode == 3u ? 8191u - row : row);
        const unsigned b = 28191u - a;
        const char* params = mode == 2u ? "unsigned y, unsigned x" : "unsigned x, unsigned y";
        printf("unsigned f%04u(%s) {\n", i, params);
        printf("    %s", mode == 4u ? "int tmp = " : "return ");
        for (unsigned j = 0u; j < 5u; ++j)
        {
            printf("(((x ^ %u) + (y & %u)) %s ((y + %u) ^ (x | %u)))%s",
                   a, b, mode == 5u ? "-" : "+", a, b, j == 4u ? ";\n" : " ^\n        ");
        }
        if (mode == 4u) printf("    return tmp;\n");
        printf("}\n");
        fprintf(stderr, "extern unsigned f%04u(unsigned, unsigned);\n", i);
    }
    fprintf(stderr, "int main(void) { unsigned v[8192];\n");
    for (unsigned i = 0u; i < 8192u; ++i)
    {
        fprintf(stderr, "v[%u] = f%04u(%uu, %uu);\n", i, i, 17u + 31u * i, 131u + 7919u * i);
    }
    fprintf(stderr, "return fwrite(v,sizeof(v),1,stdout) != 1; }\n");
    return 0;
}
