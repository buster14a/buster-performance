// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

// Generate valid unity units. Change which declarations are used, when they become
// live and which ones fit an entire queue. No library headers or clock macros.
typedef struct Signature Signature;
struct Signature
{
    const char* result;
    const char* named;
    const char* plain;
    const char* body;
    const char* args;
    const char* read;
};

static const Signature signatures[] = {
    { "D", "C a, D b", "C, D", "a + b", "23, 3.5", "" },
    { "Q", "T a, P *p", "T, P*", "(Q)a + p->x * 7 + p->y", "511, &p", "" },
    { "U", "Q a, C b, D c, U d", "Q, C, D, U", "a + (U)c + d + b", "0x10000003fULL, 2, 4.5, 6", "" },
    { "T", "S a, U b, S c, T d, C e", "S,U,S,T,C", "a + b + c + d + e", "-1, 23, 7, 9, 211", "" },
    { "P", "Q a, I b", "Q,I", "(P){(int)a + b, b + 3}", "31, 19", ".x" },
    { "I", "S a, D *b, Q *c", "S,D*,Q*", "a + (I)*b + (I)*c", "-2, &d, &q", "" },
    { "F", "F a, D b, F c", "F,D,F", "a * b + c", "1.25f, 4.0, 7.5f", "" },
    { "Q", "P a, Q b", "P,Q", "a.x + a.y * b", "p, 41", "" },
    { "I", "U a, C b, T c, C *v", "U,C,T,C*", "a + b + c + *v", "127, 254, 211, &v", "" },
    { "I", "P *a, D *b", "P*,D*", "a->x + (I)*b", "&p, &d", "" },
    { "P", "D *b", "D*", "(P){1, (I)*b}", "&d", ".y" },
    { "N", "const N *s, U a", "const N*, U", "*s + a", "&n, 4095", "" },
    { "Q", "Q a, Q b, Q c, Q d, Q e, Q f, C g", "Q,Q,Q,Q,Q,Q,C", "a + b + c + d + e + f + g", "1, 2, 3, 4, 5, 6, 252", "" },
    { "I", "K a, P b, Q c", "K,P,Q", "a + b.x + (I)c", "K1, p, 121", "" },
    { "D", "L a, F b", "L, F", "(D)a + b", "1000L, 3.75f", "" },
    { "I", "A a, C *p", "A, C*", "(a ? *p : 0)", "22, &v", "" },
    { "I", "I (*f)(I), S a", "I (*)(I), S", "f(a)", "plus, -3", "" },
    { "Q", "Q *a, P *b, P *c, Q *d", "Q*, P*, P*, Q*", "*a + b->x + c->y + *d", "&q, &p, &p, &q", "" },
    { "W", "W a, D b", "W,D", "(W){a.x + 3, a.y + b, a.z + 1}", "w, 6.25", ".y" },
    { "U", "J a, Q b", "J, Q", "*a + (U)b", "&u, 53", "" },
};

static const Signature* signature(unsigned seed, unsigned i)
{
    const unsigned step = 1u + 2u * ((seed / 3u) % 8u);
    return &signatures[(seed + step * i) % (sizeof(signatures) / sizeof(*signatures))];
}

static bool named(unsigned i, unsigned seed)
{
    return (i + seed) % 11u != 0u && i % ((seed & 3u) + 1u) == 0u;
}

static void locals(void)
{
    puts("P p = {12, 14}; Q q = 321; D d=52.5; C v=231; N n=50; W w={9, 3.75, 4}; U u = 43;");
}

static void apply(unsigned i, unsigned seed, bool ptr)
{
    const Signature* const s = signature(seed, i);
    if (ptr)
    {
        printf("{ %s (*volatile g)(%s) = &f%u;\n", s->result, s->plain, i);
        printf("h=h*29u + (Q)g(%s)%s; }\n", s->args, s->read);
    }
    else
    {
        printf("h=h*17u + (Q)f%u(%s)%s;\n", i, s->args, s->read);
    }
}

int main(int argc, char** argv)
{
    const unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 0) : 0u;
    const unsigned count = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 0) : 71u;
    puts("#include \"a.c\"\n#include \"b.c\"\n#include \"c.c\"");
    puts("typedef unsigned long long Q; typedef long L; typedef unsigned T; typedef unsigned char C; typedef short S;"
         "typedef int I; typedef unsigned U; typedef double D; typedef float F; typedef signed char N; typedef _Bool A;"
         "typedef enum K { K0 = 11, K1 = 71 } K; typedef U *J; typedef struct {int x,y;} P;"
         "typedef struct { Q x; D y; Q z; } W; int no_such_function(void);"
         "static int plus(int x) {return x+11;}");
    for (unsigned i = 0u; i < count; i += 1u)
    {
        const Signature* const s = signature(seed, i);
        printf("static %s f%u(%s);\n", s->result, i, (seed + i) % 3u == 0u ? s->named : s->plain);
    }
    puts("Q early(void){ Q h=7;");
    locals();
    for (unsigned i = 0u; i < count; i += 1u)
    {
        if (named(i, seed) && (seed * 3u + i) % 9u == 1u)
        {
            apply(i, seed, (seed & 2u) == 0u);
        }
    }
    puts("return h; }");
    for (unsigned j = 0u; j < count; j += 1u)
    {
        const unsigned i = (seed & 4u) != 0u ? count - j - 1u : j;
        const Signature* const s = signature(seed, i);
        if (i % 31u == seed % 31u)
        {
            printf("static %s f%u(%s);\n", s->result, i, s->plain);
        }
        printf("static %s f%u(%s){ %sreturn %s; }\n", s->result, i, s->named,
               named(i, seed) ? "" : "(void)no_such_function(); ", s->body);
        if ((i + seed) % 17u == 0u)
        {
            printf("static %s f%u(%s);\n", s->result, i, s->plain);
        }
        if (named(i, seed) && (seed + i) % 35u == 2u)
        {
            printf("static %s (*volatile addr%u)(%s)=f%u;\n", s->result, i, s->plain, i);
        }
    }
    puts("unsigned long long check(void){ Q h=early();");
    locals();
    for (unsigned i = 0u; i < count; i += 1u)
    {
        if (named(i, seed))
        {
            const Signature* const s = signature(seed, i);
            if ((seed + i) % 35u == 2u)
            {
                printf("h=h*37u + (Q)addr%u(%s)%s;\n", i, s->args, s->read);
            }
            apply(i, seed, (i + seed) % 3u == 0u);
        }
    }
    puts("return h; }");
    return 0;
}
