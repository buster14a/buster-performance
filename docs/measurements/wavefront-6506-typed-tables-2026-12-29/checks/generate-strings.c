// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

// A macro argument is reused in the initializer and in sizeof. The compiled object is
// compared to the parent at every split, and check() is also linked against a Clang driver.
static void emit_string(unsigned i, unsigned seed)
{
    const unsigned mode = (i + seed) % 17u;
    if (mode == 3u)
    {
        printf("u8");
    }
    printf("\"");
    if (mode != 0u)
    {
        printf("%u", i);
        const unsigned n = mode == 2u ? 62u : mode == 4u ? 127u : mode == 7u ? 81u : (seed * i + 37u) % 32u;
        for (unsigned j = 0u; j < n; j += 1u)
        {
            printf("%c", 'a' + (i + j) % 26u);
        }
        if (mode == 5u || mode == 6u)
        {
            printf("\\n\\000\\x41\\\"\\\\\\r");
        }
        if (mode == 9u)
        {
            printf("\\t\\n\\u00ff\\101");
        }
    }
    printf("\"");
    if (mode == 8u)
    {
        printf(" \"additional\"");
    }
}

int main(int argc, char** argv)
{
    const unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 0) : 0u;
    const unsigned rows = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 0) : 131u;
    const char* const types[] = { "unsigned char", "unsigned short", "unsigned", "unsigned long" };
    const char* const pointers[] = { "s", "(s)", "(C*)s", "(C*)(s)" };
    const char* const expr[] = { "sizeof(s) - x", "sizeof(s) + x", "sizeof(s)", "sizeof(s) - 1" };
    printf("typedef char C; typedef char D;\n");
    printf("typedef struct %s {const char* text; %s size;} R;\n", (seed & 4u) == 0u ? "" : "__attribute__((packed))", types[seed % 4u]);
    printf("#define ROW(s,x) { %s, %s%s }\n", pointers[(seed >> 3u) % 4u], expr[(seed >> 5u) % 4u], seed % 2u ? "," : "");
    printf("static %sR table[] = {\n", seed % 3u == 1u ? "_Thread_local " : "const ");
    for (unsigned i = 0u; i < rows; i += 1u)
    {
        if (i == 45u && (seed & 1u) != 0u)
        {
            printf("[52] = ");
        }
        if (i == 17u)
        {
            printf("{ (D*)(\"other\"), sizeof(\"name mismatch\") - 1 },\n");
        }
        else if (i == 31u)
        {
            printf("{ \"mixed\", sizeof(\"difference\") - 1 },\n");
        }
        else if (i == 57u)
        {
            printf("{ \"mixed\", 433 },\n");
        }
        else if (i == 83u)
        {
            printf("{ \"just one\" },\n");
        }
        else
        {
            printf("ROW(");
            emit_string(i, seed);
            printf(", %u),\n", i % 15u);
        }
    }
    if ((seed & 2u) != 0u)
    {
        printf("[7].text = \"overwritten\", [4].size = 121, [19] = {\"another\", 123},\n");
    }
    printf("};\n");
    printf("static %sconst char* ptrs[] = {\n", seed % 3u == 2u ? "_Thread_local " : "");
    for (unsigned i = 0u; i < rows; i += 1u)
    {
        if (i == 39u && (seed & 2u) != 0u)
        {
            printf("[44] = ");
        }
        if (i == 17u)
        {
            printf("(const char*)0, ");
        }
        else if (i == 46u)
        {
            printf("\"addition\" + 2, ");
        }
        else
        {
            emit_string(i, seed * 11u);
            printf(",\n");
        }
    }
    if ((seed & 4u) != 0u)
    {
        printf("[7] = \"overwrite\", [12] = 0, [21] = \"tail\",\n");
    }
    printf("};\n");
    printf("unsigned long long check(void) { unsigned long long sum=0; "
           "for(unsigned i=0;i<sizeof(ptrs)/sizeof(ptrs[0]);i++){const char* s=ptrs[i];"
           "if(s){while(*s){sum=sum*17+(unsigned char)(*s++);}}}for(unsigned i=0;i<sizeof(table)/sizeof(table[0]);i++){"
           "sum=sum*91+table[i].size; const char *p=table[i].text; if(p){while(*p){sum=sum*131+(unsigned char)(*p++);}}}return sum;}\n");
    return 0;
}
