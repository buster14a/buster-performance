// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Generate a separate caller. The declarations in cases.h are the original
// function signatures, with bodies removed. No inlining across the two units.
#include <stdio.h>
#include <stdlib.h>

static void definitions(unsigned id, unsigned depth)
{
    printf("T%u g%u, *p%u;\n", id, id, id);
    printf("T%u r%u(void) { return g%u; }\n", id, id, id);
    printf("static int test%u(int x)\n{\n", id);
    printf("    T%u_0 t0 = x;\n", id);
    for (unsigned layer = 1; layer <= depth; ++layer)
    {
        printf("    T%u_%u t%u = &t%u;\n", id, layer, layer, layer-1);
    }
    printf("    T%u a = t%u, pair[2] = { a, a };\n", id, depth);
    printf("    struct S%u s = { a };\n", id);
    printf("    _Atomic(T%u) atom = a;\n", id);
    printf("    g%u = a;\n    p%u = &a;\n", id, id);
    const char* const args[] = { "&a", "&a", "&s", "", "&a", "&a", "&atom", "&pair", "&a", "&a" };
    for (unsigned form = 0; form < 10; ++form)
    {
        printf("    if (f%04u%u(%s) != x) return %u;\n", id, form, args[form], id * 10 + form);
    }
    printf("    g%u = 0;\n    p%u = 0;\n", id, id);
    puts("    return 0;\n}");
}

int main(int argc, char** argv)
{
    int lo = argc == 3 ? atoi(argv[1]) : 0;
    int hi = argc == 3 ? atoi(argv[2]) : 6;
    if (lo < 0 || hi < lo || hi > 11) return 1;
    puts("#include <stdio.h>\n#include \"cases.h\"");
    for (unsigned d = lo; d <= (unsigned)hi; ++d)
    {
        for (unsigned i = 2u << d; i < (4u << d); ++i) definitions(i, d);
    }
    puts("int main(void)\n{\n    int fail = 0;\n    for (unsigned k = 0; k < 256 && !fail; k += 1)\n    {");
    for (unsigned d = lo; d <= (unsigned)hi; ++d)
    {
        for (unsigned i = 2u << d; i < (4u << d); ++i)
        {
            printf("        if (!fail) fail = test%u((int)(k * 2654435761u + %uu));\n", i, i);
        }
    }
    puts("    }\n    if (fail) fprintf(stderr, \"FAIL f%05d\\n\", fail);");
    printf("    else puts(\"PASS %u calls\");\n", 2560u * ((4u << hi) - (2u << lo)));
    puts("    return fail != 0;\n}");
    return !!ferror(stdout);
}
