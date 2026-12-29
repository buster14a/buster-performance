// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

// 32-to-128-byte rows with nested literal/length pairs and pure integer expressions.
// Perturb both operands and kinds, interrupt the run with other legal expression forms.
static void literal(unsigned i, unsigned j, unsigned s)
{
    if (i == 39u && j == 0u)
    {
        printf("{(D*)\"a\", sizeof(\"bb\")-1}");
    }
    else if (i == 42u && j == 0u)
    {
        printf("L(u8\"small\",1)");
    }
    else if (i == 71u && j == 0u)
    {
        printf("L(\"alpha\" \"beta\",1)");
    }
    else if (i == 24u && j == 1u)
    {
        printf("{\"over\"+1, 3}");
    }
    else
    {
        printf("L(\"");
        if ((i + j + s) % 17u != 0u)
        {
            printf("%u_%u", i, j);
            if ((i + 2u * j + s) % 11u == 0u)
            {
                printf("\\n\\0\\\"\\\\\\r");
            }
            if ((i + j + s) % 29u == 0u)
            {
                for (unsigned k = 0u; k < i % 128u + 65u; k += 1u)
                {
                    putchar((int)('a' + k % 26u));
                }
            }
        }
        printf("\", %u)", (i + s * (j + 1u)) % 13u);
    }
}

static void arithmetic(unsigned i, unsigned s)
{
    const unsigned run = (i / (s % 15u + 1u)) % 16u;
    if (i == 34u)
    {
        printf("(unsigned)(A | B | C)");
    }
    else if (i == 55u)
    {
        printf("B + D0 + (3*7)");
    }
    else if (i == 59u || i == 63u)
    {
        printf("(A * 8) | (19034 + B)");
    }
    else
    {
        printf("(A * %u) | (B * %u) | (C * %u) | (%s * %u) | (D0 * %u) | (B * %u) | (A * %u)",
               run & 1u, run >> 1u & 1u, run >> 2u & 1u, (i / 9u % 2u) ? "A" : "D0", run >> 3u & 1u,
               run & 2u, run & 4u, run & 8u);
    }
}

int main(int argc, char** argv)
{
    const unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 0) : 0u;
    const unsigned n = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 0) : 137u;
    const char* const sizes[] = { "unsigned char", "unsigned short", "unsigned int", "unsigned long" };
    const char* const casts[] = { "x", "(x)", "(C0*)x", "(C0*)(x)" };
    const unsigned pairs = 1u + seed / 4u % 6u;
    const char* const packed = seed % 3u == 0u ? "__attribute__((packed))" : "";
    puts("typedef char C0; typedef char D; enum { A=3, B=16, C=64, D0=512 };");
    printf("#define L(x,y) {%s, sizeof(x) %c y,}\n", casts[seed / 11u % 4u], seed % 2u ? '+' : '-');
    printf("typedef struct %s {const char* str; %s n;} S;\n", packed, sizes[seed % 4u]);
    printf("typedef struct %s { %s f; signed short tag; S e; } Nested;\n", packed, sizes[(seed >> 3u) % 4u]);
    printf("typedef struct %s {", packed);
    for (unsigned j = 0u; j < pairs; j += 1u)
    {
        printf(" S s%u;", j);
    }
    printf(" %s kind; Nested n; } R;\n", sizes[(seed + 1u) % 4u]);
    printf("static %sR rows[] = {\n", seed % 4u == 2u ? "_Thread_local " : "const ");
    for (unsigned i = 0u; i < n; i += 1u)
    {
        if (i == 39u && seed % 2u == 0u)
        {
            printf("[44] = ");
        }
        printf("{ ");
        for (unsigned j = 0u; j < pairs; j += 1u)
        {
            literal(i, j, seed);
            printf(", ");
        }
        printf("(C * %u) | (A * %u), { ", i / 7u % 3u, i / 13u % 5u);
        arithmetic(i, seed);
        printf(", %s, ", i % 2u == 0u ? "B" : "D0");
        literal(i, pairs, seed);
        printf(" %s} %s},\n", seed & 2u ? "," : "", seed & 1u ? "," : "");
    }
    if ((seed & 2u) != 0u)
    {
        printf("[7].n.e = L(\"another\",1), [5].s0.str = \"changed\", [6].n.tag = 5,\n");
    }
    printf("};\n");
    puts("static unsigned long long add(unsigned long long h, const S* p) {h=h*9+p->n; const char *s=p->str;"
         " if(s)while(*s){h=h*11+(unsigned char)*s; s++;}return h;}");
    puts("unsigned long long check(void) { unsigned long long h=0; for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++){"
         " const R* p=&rows[i]; h=h*19+p->kind; h=h*17+p->n.f; h=h*23+p->n.tag;");
    for (unsigned j = 0u; j < pairs; j += 1u)
    {
        printf("h=add(h,&p->s%u);\n", j);
    }
    puts("h=add(h,&p->n.e);}return h;}");
    return 0;
}
