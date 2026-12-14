// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// regfuzz SEED FUNCTIONS CASE: random functions that keep many temporaries live (#3743), written to CASE.c, with a
// CASE_main.c that calls each with fixed arguments and prints the results. Compiled by the tape path and by clang at
// -O0 with -fwrapv, the two programs must print the same lines. The expressions have no undefined behaviour under
// -fwrapv: divisors are 1 to 8, shift counts are masked to the operand's width, indices are masked to the arrays'.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint64_t fuzz_state;

static uint32_t fuzz_next(uint32_t bound)
{
    fuzz_state ^= fuzz_state << 13;
    fuzz_state ^= fuzz_state >> 7;
    fuzz_state ^= fuzz_state << 17;
    return (uint32_t)(fuzz_state % bound);
}

// Leaves: the parameters, the locals, small constants, loads through the arrays and records.
static void fuzz_leaf(FILE* out)
{
    switch (fuzz_next(14))
    {
        case 0: fprintf(out, "a"); break;
        case 1: fprintf(out, "b"); break;
        case 2: fprintf(out, "c"); break;
        case 3: fprintf(out, "d"); break;
        case 4: fprintf(out, "%d", (int)fuzz_next(200) - 100); break;
        case 5: fprintf(out, "x"); break;
        case 6: fprintf(out, "y"); break;
        case 7: fprintf(out, "arr[%u]", fuzz_next(8)); break;
        case 8: fprintf(out, "p->a"); break;
        case 9: fprintf(out, "q[%u]->b", fuzz_next(4)); break;
        case 10: fprintf(out, "(long)(p - q[(i + %u) & 3])", fuzz_next(4)); break;
        case 11: fprintf(out, "(long)(q[%u] - q[i & 3])", fuzz_next(4)); break;
        case 12: fprintf(out, "(long)s[(i + 1) & 7]"); break;
        default: fprintf(out, "s[i & 7]"); break;
    }
}

static void fuzz_expr(FILE* out, uint32_t depth)
{
    if (depth == 0u || fuzz_next(10) < 2u)
    {
        fuzz_leaf(out);
    }
    else
    {
        static const char* const binaries[] = { "+", "-", "*", "&", "|", "^" };
        switch (fuzz_next(13))
        {
            case 0:
            case 1:
            case 2:
                // A right-leaning chain: the left operand computed and held while the right one is made.
                fprintf(out, "(");
                fuzz_expr(out, 1);
                fprintf(out, " %s ", binaries[fuzz_next(6)]);
                fuzz_expr(out, depth - 1u);
                fprintf(out, ")");
                break;
            case 3:
                fprintf(out, "(");
                fuzz_expr(out, depth - 1u);
                fprintf(out, " %s (((", fuzz_next(2) != 0 ? "/" : "%");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ") & 7) + 1))");
                break;
            case 4:
                fprintf(out, "(long)((unsigned long)(");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ") %s ((", fuzz_next(2) != 0 ? "<<" : ">>");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ") & 63))");
                break;
            case 5:
            case 6:
                fprintf(out, "(");
                fuzz_expr(out, depth - 1u);
                fprintf(out, " %s ", fuzz_next(2) != 0 ? ">" : "==");
                fuzz_expr(out, 1);
                fprintf(out, " ? ");
                fuzz_expr(out, depth - 1u);
                fprintf(out, " : ");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ")");
                break;
            case 7:
                fprintf(out, "(");
                fuzz_expr(out, depth - 1u);
                fprintf(out, " %s ", fuzz_next(2) != 0 ? "&&" : "||");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ")");
                break;
            case 8:
                fprintf(out, "h(");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ", ");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ")");
                break;
            case 9:
                fprintf(out, "(%s)(", fuzz_next(2) != 0 ? "int" : "short");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ")");
                break;
            case 10:
                fprintf(out, "(unsigned)(");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ")");
                break;
            case 11:
                fprintf(out, "(");
                fuzz_expr(out, depth - 1u);
                fprintf(out, " < ");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ")");
                break;
            default:
                fprintf(out, "(long)(p - q[(");
                fuzz_expr(out, depth - 1u);
                fprintf(out, ") & 3])");
                break;
        }
    }
}

int main(int argc, char** argv)
{
    int status = 1;
    if (argc == 4)
    {
        fuzz_state = 0x9e3779b97f4a7c15ull ^ (uint64_t)strtoull(argv[1], NULL, 10) * 0x100000001b3ull;
        const uint32_t count = (uint32_t)strtoul(argv[2], NULL, 10);
        char path[4096];
        snprintf(path, sizeof(path), "%s.c", argv[3]);
        FILE* const out = fopen(path, "w");
        snprintf(path, sizeof(path), "%s_main.c", argv[3]);
        FILE* const driver = fopen(path, "w");
        if (out != NULL && driver != NULL)
        {
            const char* const prelude = "struct V { int a; int b; int c; };\n";
            fprintf(out, "%slong h(long u, long v);\n", prelude);
            fprintf(driver, "#include <stdio.h>\n%slong h(long u, long v) { return u * 3 - v; }\n", prelude);
            for (uint32_t f = 0; f < count; f += 1)
            {
                const uint32_t statements = 1u + fuzz_next(4);
                fprintf(out, "long f%u(long a, long b, long c, long d, struct V* p, struct V** q, long i, int* arr, short* s)\n{\n    long x = a ^ i;\n    long y = b;\n", f);
                for (uint32_t k = 0; k < statements; k += 1)
                {
                    const uint32_t form = fuzz_next(8);
                    if (form == 0u)
                    {
                        fprintf(out, "    y = x++;\n");
                    }
                    else if (form == 1u)
                    {
                        fprintf(out, "    p->c = q[(i + 1) & 3]->a++;\n");
                    }
                    else if (form == 2u)
                    {
                        fprintf(out, "    arr[(");
                        fuzz_expr(out, 2u + fuzz_next(3));
                        fprintf(out, ") & 7] = (int)(");
                        fuzz_expr(out, 3u + fuzz_next(4));
                        fprintf(out, ");\n");
                    }
                    else
                    {
                        fprintf(out, "    %s = ", fuzz_next(2) != 0 ? "x" : "y");
                        fuzz_expr(out, 3u + fuzz_next(5));
                        fprintf(out, ";\n");
                    }
                }
                fprintf(out, "    return ");
                fuzz_expr(out, 3u + fuzz_next(5));
                fprintf(out, " + x * 7 + y;\n}\n");
                fprintf(driver, "long f%u(long a, long b, long c, long d, struct V* p, struct V** q, long i, int* arr, short* s);\n", f);
            }
            fprintf(driver, "int main(void)\n{\n    static struct V records[100];\n    for (int k = 0; k < 100; k += 1) { records[k].a = k * 7 - 300; records[k].b = k * k - 2000; records[k].c = k; }\n");
            fprintf(driver, "    struct V* q[4] = { records + 3, records + 17, records + 40, records + 71 };\n    int arr[8] = { 5, -9, 1234, -77, 3, 0, 99, -1 };\n    short s[8] = { -5, 17, 300, -3000, 8, 1, -1, 42 };\n");
            for (uint32_t f = 0; f < count; f += 1)
            {
                fprintf(driver, "    printf(\"f%u %%ld %%ld\\n\", f%u(3, -5, 7, 11, records + 90, q, %u, arr, s), f%u(-1000003, 77, -13, 2, records + 55, q, %u, arr, s));\n", f, f, f % 5u, f, (f * 3u) % 7u);
            }
            fprintf(driver, "    return 0;\n}\n");
            status = 0;
        }
        if (out != NULL)
        {
            fclose(out);
        }
        if (driver != NULL)
        {
            fclose(driver);
        }
    }
    else
    {
        fprintf(stderr, "usage: regfuzz SEED FUNCTIONS CASE\n");
    }
    return status;
}
