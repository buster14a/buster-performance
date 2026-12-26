// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exercise value liveness across calls, control, casts and temporary arrays.
// All data arithmetic is unsigned, indices bounded and calls free of side
// effects. Compare to both GCC and Clang, never use this for timings.
#define main ordinary_main
#include "challenges.c"
#undef main

static unsigned profile;

static void tree(unsigned nodes)
{
    static const char* const leaf[] = {
        "x", "y", "w", "a[1]", "p->l", "p->r", "(unsigned)(unsigned char)w", "a[x & 3u]",
        "(unsigned)(x < y)", "tap(y + 1u)", "next(x)", "pair(y, w)", "tap(a[2])"
    };
    static const char* const op[] = { " + ", " * ", " ^ ", " | ", " & ", " - " };
    if (nodes <= 1u)
    {
        if (pick(8u))
        {
            printf("%s", leaf[pick(sizeof(leaf) / sizeof(*leaf))]);
        }
        else
        {
            printf("%uu", pick(1000000u));
        }
    }
    else
    {
        unsigned a = 1u + pick(nodes - 1u);
        unsigned b = nodes - a;
        const unsigned what = pick(12u);
        if (profile == 1 && what >= 4u && a > 1u && b > 1u)
        {
            printf("(((");
            tree(a / 2u);
            printf(") & 5u) %s (", what & 1u ? "&&" : "||");
            tree(b / 2u);
            printf(") ? (");
            tree(a - a / 2u);
            printf(") : (");
            tree(b - b / 2u);
            printf("))");
        }
        else if (profile == 2 && what >= 4u)
        {
            printf("((unsigned)(");
            tree(a);
            printf(") + ");
            if (what & 1u)
            {
                printf("a[(");
                tree(b);
                printf(") & 3u]");
            }
            else
            {
                printf("next((unsigned short)(");
                tree(b);
                printf("))");
            }
            printf(")");
        }
        else if (profile == 3 && what >= 3u)
        {
            printf("pair(");
            tree(a);
            printf(", ");
            tree(b);
            printf(")");
        }
        else
        {
            const char* const symbol = op[pick(sizeof(op) / sizeof(*op))];
            printf("(");
            if (what == 0u)
            {
                printf("~(unsigned)");
            }
            tree(a);
            printf("%s", symbol);
            tree(b);
            printf(")");
        }
    }
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc == 4)
    {
        seed = (uint32_t)strtoul(argv[2], NULL, 0);
        const unsigned nodes = (unsigned)strtoul(argv[3], NULL, 0);
        profile = !strcmp(argv[1], "control") ? 1u : !strcmp(argv[1], "index") ? 2u :
                  !strcmp(argv[1], "call") ? 3u : 0u;
        if (nodes && nodes <= 256u)
        {
            puts("struct R { unsigned l, r; };");
            puts("static unsigned tap(unsigned x) { return x * 65537u + 123u; }");
            puts("static unsigned pair(unsigned x, unsigned y) { return x * 977u - y * y; }");
            puts("static unsigned (*volatile next)(unsigned) = tap;");
            for (unsigned j = 0u; j < 17u; ++j)
            {
                printf("static unsigned f%u(unsigned x, unsigned y, const struct R *p, const unsigned *a){\n", j);
                puts("unsigned w = tap(x ^ y);");
                printf("return ");
                tree(nodes);
                puts("; }");
            }
            printf("unsigned checksum(void) { unsigned h = %uu;\n", seed);
            puts("for (unsigned i = 0; i < 13; ++i) {");
            puts("struct R s = {i + 1u, h}; unsigned a[] = {i, h + 1u, h * 37u, 119u};");
            for (unsigned j = 0u; j < 17u; ++j)
            {
                printf("h = (h * 31u) ^ f%u(h, i, &s, a);\n", j);
            }
            puts("} return h; }");
            rc = 0;
        }
    }
    return rc;
}
