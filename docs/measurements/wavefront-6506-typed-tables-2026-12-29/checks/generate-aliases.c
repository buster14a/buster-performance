// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

#include <stdio.h>
#include <stdlib.h>

// Vary the length and type of runs, with changes to the first, interior
// and last alias. Each check compares with an independently spelled type.
typedef struct Alias Alias;
struct Alias
{
    const char* named;
    const char* plain;
};

static const Alias parameters[] = {
    { "I a", "int" },
    { "C a, U b, S c", "signed char, unsigned, short" },
    { "Q q, U *p, const C *c", "unsigned long long, unsigned*, const signed char*" },
    { "F x, const D d, P p", "float, double, struct Pair" },
    { "const P *c, Q *p, D d, I I", "const struct Pair*, unsigned long long*, double, int" },
    { "Long a, Long *b, const Long *c", "long long, long long*, const long long*" },
    { "P a, X b, C c, I d, Q e, S f", "struct Pair, union Number, signed char, int, unsigned long long, short" },
    { "I a, I b, I c, I d, I e, I f, I g", "int, int, int, int, int, int, int" },
    { "U a,U b,U c,U d,U e,U f,U g,U h,U i,U j", "unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned" },
    { "C *a,S *b,F c,D d,U e,Q f,I g,P h,Q i,X j", "signed char*,short*,float,double,unsigned,unsigned long long,int,struct Pair,unsigned long long,union Number" },
    { "const C *a,S *b,F c,D d,U e,Q f,I g,P h,Q i,X j", "const signed char*,short*,float,double,unsigned,unsigned long long,int,struct Pair,unsigned long long,union Number" },
    { "const C *a, const I *b, const P *c, D d, Q e, Q f, Q g, X h, I i", "const signed char*,const int*,const struct Pair*,double,unsigned long long,unsigned long long,unsigned long long,union Number,int" },
    { "I I, U b, Q c", "int, unsigned, unsigned long long" },
    { "C C, Q Q, P P, S S, X X", "signed char, unsigned long long, struct Pair, short, union Number" },
    { "P p, const P *c, P *q, X X", "struct Pair, const struct Pair*, struct Pair*, union Number" },
    { "I x, I *p, I z, I *r, I I", "int, int*, int, int*, int" },
    { "const P *a, X *b, U c, const D *d, C *e", "const struct Pair*, union Number*,unsigned,const double*,signed char*" },
    { "const C c, const Long n", "signed char, long long" },
    { "const N *s, L *p, Long a", "const unsigned char*, long*, long long" },
    { "const X *x, D y, S z", "const union Number*, double, short" },
    { "B a, B *b", "_Bool, _Bool*" },
    { "const I *const a, I *restrict b", "const int*, int*" },
    { "I args[4], C *p", "int*, signed char*" },
    { "I (*x)(I), S y", "int (*)(int), short" },
    { "I x, ...", "int, ..." },
    { "I x, const I **p", "int, const int**" },
    { "void", "void" },
    { "I, U, P, Q", "int, unsigned, struct Pair, unsigned long long" },
    { "volatile U *p, D f", "volatile unsigned*, double" },
    { "I a, const P *b, I c, I d, Q e, S f, P g, I h", "int, const struct Pair*, int, int, unsigned long long, short, struct Pair, int" },
    { "I x, D d", "int, double" },
    { "I x, D d, C c", "int, double, signed char" },
};

static const char* const results[] = {
    "void", "int", "signed char", "unsigned long long", "double", "long long", "short", "float",
    "I", "unsigned", "P", "struct Pair", "_Bool", "long", "unsigned long", "const P*",
};

static const char* result(unsigned i, unsigned seed)
{
    return results[(seed + i / (1u + 4u * ((seed / 16u) % 8u))) % (sizeof(results) / sizeof(*results))];
}

static const Alias* at(unsigned i, unsigned seed)
{
    return &parameters[(seed / 4u + (2u * (seed % 8u) + 1u) * i) % (sizeof(parameters) / sizeof(*parameters))];
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc == 3)
    {
        const unsigned seed = (unsigned)strtoul(argv[1], NULL, 10);
        const unsigned n = (unsigned)strtoul(argv[2], NULL, 10);
        puts("typedef int I; typedef signed char C; typedef unsigned U; typedef unsigned char N;");
        puts("typedef unsigned long long Q; typedef long long Long; typedef long L; typedef short S;");
        puts("typedef float F; typedef double D; typedef _Bool B;");
        puts("typedef struct Pair { I x; F y; } P; typedef union Number { Q q; D d; } X;");
        for (unsigned i = 0u; i < n; i += 1u)
        {
            printf("typedef %s (*fp%u)(%s);\n", result(i, seed), i, at(i, seed)->named);
            if ((i + seed) % 41u == 0u)
            {
                printf("typedef %s (*fp%u)(%s);\n", result(i, seed), i, at(i, seed)->plain);
            }
        }
        for (unsigned i = 0u; i < n; i += 1u)
        {
            printf("_Static_assert(_Generic((fp%u)0, %s (*)(%s):1, default:0), \"alias %u\");\n",
                   i, result(i, seed), at(i, seed)->plain, i);
        }
        puts("static unsigned long long apply(const P *p, S x, D y, Q z){return p->x + x + (int)y + z;}");
        puts("typedef unsigned long long (*Call)(const P *p, S x, D y, Q z);");
        puts("Call volatile g = apply; unsigned long long check(void){ P p = {12,3}; return g(&p,-4,2.0,99); }");
        rc = 0;
    }
    return rc;
}
