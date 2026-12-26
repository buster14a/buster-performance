// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Deterministic adversarial correctness inputs only. Never timed.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static uint32_t seed;
static uint32_t pick(unsigned n)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed % n;
}

static void atom(int right)
{
    static const char* const base[] = { "p->", "q->", "a.", "b.", "s->" };
    static const char* const field[] = { "x", "y", "z", "z", "x", "c", "u", "l" };
    static const char* const local[] = { "x", "y", "z", "i", "j", "k" };
    unsigned what = pick(right ? 8u : 7u);
    if (what < 5u)
    {
        printf("%s%s", base[what], field[pick(8u)]);
    }
    else if (what < 7u)
    {
        printf("%s", local[pick(6u)]);
    }
    else
    {
        printf("%u", pick(220u));
    }
}

static void statement(void)
{
    atom(0);
    printf(" = ");
    atom(1);
    puts(";");
}

static void columns(unsigned size)
{
    puts("typedef struct Item { unsigned x, y, z; unsigned char c; unsigned short u; unsigned long l; } Item;");
    for (unsigned f = 0; f < size; ++f)
    {
        printf("unsigned f%u(Item *p, Item *q, unsigned x) {\n", f);
        puts("Item a={11,12,13,14,15,16}, b={21,22,23,24,25,26};");
        puts("Item *s = &a; unsigned y = 41, z = 55, i = 13, j = 14, k = 15;");
        // Force a mix of register and addressable objects.
        puts("unsigned *address = &z; Item **pointer = &s;");
        puts("*address = x; *pointer = x % 2 ? &b : &a;");
        for (int j = 0; j < 5; ++j)
        {
            unsigned run = 4u + pick(20u);
            for (unsigned i = 0; i < run; ++i)
            {
                statement();
            }
            puts("if ((x ^ y) & 1u)");
            statement();
            puts("else");
            statement();
            puts("{ unsigned x = z; Item *p = &a;");
            statement();
            statement();
            puts("y += x; }");
            puts("z = (unsigned)(x + s->c + q->l + b.u);");
        }
        puts("return (unsigned)(x + y + z + i + j + k + a.x + a.y + a.z + a.l + a.c + a.u + b.x + b.y + b.z + b.l + b.c + b.u); }");
    }
    puts("unsigned checksum(void) { unsigned h = 1437; Item a={1,2,3,4,5,6}, b={7,8,9,10,11,12};");
    for (unsigned f = 0; f < size; ++f)
    {
        printf("h = (h * 41u) ^ f%u(&a, %s, h);\n", f, f % 3u ? "&b" : "&a");
    }
    puts("return h ^ a.x ^ a.u ^ b.z; }");
}

static void guards(unsigned size)
{
    for (unsigned k = 0; k < 18; k += 2)
    {
        printf("#define FLAG%u 1\n", k);
    }
    puts("unsigned checksum(void) { unsigned h = 3u;");
    for (unsigned f = 0; f < size; ++f)
    {
        const unsigned terms = 1u + pick(11);
        printf("#if ");
        for (unsigned k = 0; k < terms; ++k)
        {
            if (k)
            {
                printf("%s", pick(2) ? " && " : "||");
                if (!pick(36))
                {
                    puts("\\");
                }
            }
            if (!pick(2))
            {
                printf("%s", pick(2) ? "! " : "!");
            }
            unsigned name = pick(18);
            if (!pick(18))
            {
                printf("defined /*space*/ ( FLAG%u )", name);
            }
            else if (!pick(18))
            {
                printf("defined FLAG%u", name);
            }
            else
            {
                printf("defined(FLAG%u)", name);
            }
        }
        puts("");
        printf("h = h * 33u + %uu;\n", f);
        switch (pick(7))
        {
            case 1:
                puts("#else\nh = h * 3u;");
                break;
            case 2:
                puts("#elif defined(FLAG4)\nh = h * 5u;");
                break;
            case 3:
                puts("#if defined(FLAG3)\n#error nested\n#endif");
                break;
            case 4:
                puts("/*\n#endif\n*/\nh ^= 7u;");
                break;
            case 5:
                puts("#define TEST_MACRO 2\nh ^= TEST_MACRO;\n#undef TEST_MACRO");
                break;
            case 6:
                puts("h += (unsigned)\"#endif\"[1];");
                break;
            default:
                break;
        }
        puts("#endif");
    }
    puts("return h; }");
}

static void names(unsigned size)
{
    puts("#define HOOK(x) ((x) + 1u)\n#define FIRST 19\n#define PASTE(a,b) a##b");
    for (unsigned i = 0; i < size; ++i)
    {
        printf("#define Q%u %u\n", i, (i * 3u + 12345u) % 4321u);
        printf("#define medium_name_%u %u\n", i, (i * 19u + 54321u) % 3671u);
        if (i % 71u == 70u)
        {
            printf("#undef Q%u\n#define Q%u 27\n", i - 63u, i - 63u);
            puts("#undef FIRST\n#define FIRST 19");
        }
        if (i % 157u == 1u)
        {
            printf("#define old_%u Q%u\n#define very_long_name_for_late_collision_%u HOOK(medium_name_%u)\n", i, i, i, i);
        }
        if (i % 999u == 13u)
        {
            puts("#define ABC 19\n#undef ABC\n#define ABC 19");
        }
    }
    puts("static const unsigned values[] = {");
    for (unsigned i = 0; i < size; ++i)
    {
        printf("Q%u, medium_name_%u,\n", i, i);
        if (i % 157u == 1u)
        {
            printf("old_%u, very_long_name_for_late_collision_%u,\n", i, i);
        }
    }
    puts("FIRST, PASTE(Q, 23), 0};");
    puts("unsigned checksum(void) { unsigned h=9; for (unsigned i=0;i<sizeof(values)/sizeof(*values);++i) h = h*33u ^ values[i]; return h; }");
}

static void growth(unsigned size)
{
    puts("typedef struct Fields {");
    for (unsigned i = 0; i < size; ++i)
    {
        printf("unsigned field%u;\n", i);
    }
    puts("} Fields;\nstatic Fields a;");
    for (unsigned i = 0; i < 900u; ++i)
    {
        printf("unsigned include_label_%u(unsigned x) { return x * 3u + %uu; }\n", i, i);
    }
    puts("unsigned checksum(void) { Fields* p = &a; unsigned h = 1234567;");
    for (unsigned i = 0; i < 1900u; ++i)
    {
        unsigned dst = pick(size);
        unsigned src = pick(size);
        printf("p->field%u = h; h = h * 31u + p->field%u;\n", dst, src);
    }
    puts("return h; }");
}

static void phases(unsigned size)
{
    puts("#define CON(a,b) a##b\n#define FOO(x) ((x)+1u)\n#define ESCAPED \"a\\\\\\\"b\"");
    puts("unsigned checksum(void) { unsigned h=17;");
    for (unsigned i = 0; i < size; ++i)
    {
        // Move identifiers, escape pairs and multi-byte punctuators
        // through all alignments, including CRLF and backslash-newline.
        printf("%*s", (int)(i % 68u), "");
        switch (pick(13))
        {
            case 0:
                printf("h ^= %u; // a comment\r\n", pick(10000u));
                break;
            case 1:
                puts("h = F\\\nOO(h);");
                break;
            case 2:
                puts("h += 0177u + (unsigned)(0x1.dp+1) + 0x5E + 0; /*word*/");
                break;
            case 3:
                puts("h = CON(FO,O)(h);");
                break;
            case 4:
                puts("h += (unsigned)ESCAPED[2]; /* ' # \\ */");
                break;
            case 5:
                puts("h ^= (unsigned)\"abc\" \"xyz\"[4];");
                break;
            case 6:
                puts("h += \\\r\n 1u;");
                break;
            case 7:
                puts("h = h == 42 ? 18 : (h << 1) | (h >> 1);");
                break;
            case 8:
                puts("h += (unsigned)('\\101' + '\\x40' + '\\n');");
                break;
            case 9:
                puts("h = (h > 4u) && (h < 13u) ? 0u : (h ^ 3u);");
                break;
            case 10:
                puts("h = (h + 3u) / 5u; /* #if */");
                break;
            default:
                printf("h += %u;\n", pick(50000000u));
                break;
        }
    }
    puts("return h; }");
}

int main(int argc, char** argv)
{
    int rc = 0;
    if (argc != 4)
    {
        rc = 2;
    }
    else
    {
        seed = (uint32_t)strtoul(argv[2], NULL, 0);
        const unsigned size = (unsigned)strtoul(argv[3], NULL, 0);
        puts("// Generated by challenges.c, correctness inputs only.");
        if (!strcmp(argv[1], "columns"))
        {
            columns(size);
        }
        else if (!strcmp(argv[1], "guards"))
        {
            guards(size);
        }
        else if (!strcmp(argv[1], "names"))
        {
            names(size);
        }
        else if (!strcmp(argv[1], "growth"))
        {
            growth(size);
        }
        else if (!strcmp(argv[1], "phases"))
        {
            phases(size);
        }
        else
        {
            rc = 2;
        }
    }
    return rc;
}
