// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check and count the pinned audit's results. Concatenate the result TSVs in the documented order.
// This checks the observation, not the desired behaviour of a future compiler.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { max_rows = 1024, max_groups = 128 };
typedef struct Count Count;
struct Count
{
    char name[96];
    const char* kind;
    int units;
    int miss[2];
    int both;
    int refused[2];
    int fallback;
    int verifier;
};
static Count groups[max_groups];
static char seen[max_rows][96];
static unsigned units;
static unsigned line;

static void check(bool ok, const char* reason)
{
    if (!ok)
    {
        fprintf(stderr, "readout: line %u: %s\n", line, reason);
        exit(2);
    }
}

static bool eq(const char* a, const char* b)
{
    return strcmp(a, b) == 0;
}

static Count* group(const char* name, const char* kind)
{
    unsigned i = 0;
    while (i < max_groups && groups[i].kind != NULL && !(eq(groups[i].name, name) && eq(groups[i].kind, kind)))
    {
        ++i;
    }
    check(i < max_groups && strlen(name) < sizeof(groups[i].name), "too many groups or name too long");
    Count* g = &groups[i];
    g->kind = kind;
    strcpy(g->name, name);
    return g;
}

static void count(Count* g, bool cc, bool opt, bool cc_refusal, bool opt_refusal, bool fallback, bool verifier)
{
    ++g->units;
    g->miss[0] += cc;
    g->miss[1] += opt;
    g->both += cc && opt;
    g->refused[0] += cc_refusal;
    g->refused[1] += opt_refusal;
    g->fallback += fallback;
    g->verifier += verifier;
}

int main(void)
{
    const char* const run[] = { "clang", "gcc", "clang2", "gcc2", "ubsan", "cc", "opt", "verify", "strict", "o1", "o3" };
    const char* const pair[] = { "clang", "gcc", "cc", "opt", "verify", "strict", "gnu-clang", "gnu-gcc",
                                 "gnu-cc", "gnu-opt", "ped-cc", "ped-opt" };
    unsigned rows = 0, span = 0;
    char name[96], id[96], kind[32], result[24][32], exits[24][32];
    char buf[2048];
    while (fgets(buf, sizeof(buf), stdin) != NULL)
    {
        ++line;
        if (strncmp(buf, "family\tid\t", 10) == 0)
        {
            check(rows == 0, "header in a case");
            continue;
        }
        char* f[11];
        for (unsigned i = 0; i < 11; ++i)
        {
            f[i] = strtok(i == 0 ? buf : NULL, "\t\n");
            check(f[i] != NULL, "missing field");
        }
        check(strtok(NULL, "\t\n") == NULL, "extra field");
        if (rows == 0)
        {
            check(units < max_rows && strlen(f[0]) < sizeof(name) && strlen(f[1]) < sizeof(id) &&
                  strlen(f[3]) < sizeof(kind), "too many units or field too long");
            strcpy(name, f[0]);
            strcpy(id, f[1]);
            strcpy(kind, f[3]);
            for (unsigned i = 0; i < units; ++i)
            {
                check(!eq(id, seen[i]), "duplicate id");
            }
            strcpy(seen[units++], id);
            span = eq(kind, "run") ? 11 : 24;
        }
        const bool program = span == 11;
        const bool control = rows >= 12;
        check(eq(f[0], name) && eq(f[1], id) && eq(f[3], control ? "control" : kind), "case order");
        check(eq(f[4], program ? run[rows] : pair[rows % 12]), "driver order");
        check(strlen(f[9]) < sizeof(result[rows]) && strlen(f[8]) < sizeof(exits[rows]), "result too long");
        strcpy(result[rows], f[9]);
        strcpy(exits[rows], f[8]);
        const bool reference = strstr(f[4], "clang") != NULL || strstr(f[4], "gcc") != NULL || eq(f[4], "ubsan");
        const bool ok = eq(f[5], "0");
        check(ok || eq(f[5], "1"), "abnormal compiler exit");
        if (!reference || ok)
        {
            check(eq(f[6], ok ? "fresh" : "absent") && eq(f[7], ok ? "fresh" : "absent"), "output contract");
        }
        if (control)
        {
            check(ok || (eq(f[4], "strict") && eq(f[9], "fallback")), "refused control");
        }
        if (program)
        {
            check(eq(f[9], "right") || eq(f[9], "wrong") || eq(f[9], "diagnosed") ||
                  (eq(f[4], "strict") && eq(f[9], "fallback")), "non-classified program");
        }
        if (++rows < span)
        {
            continue;
        }
        const unsigned c = program ? 5 : 2;
        const unsigned o = c + 1;
        const char* failure = program ? "wrong" : "silent";
        const bool cc = eq(result[c], failure);
        const bool opt = eq(result[o], failure);
        const bool cr = program && eq(result[c], "diagnosed");
        const bool orf = program && eq(result[o], "diagnosed");
        const bool strict = eq(result[o + 2], "fallback");
        const bool verifier = !eq(result[o], result[o + 1]);
        if (program)
        {
            for (unsigned i = 0; i < c; ++i)
            {
                if (cc || opt || cr || orf)
                {
                    check(eq(result[i], "right"), "disputed reference for a reported failure");
                }
            }
            for (unsigned i = 7; i <= 10; ++i)
            {
                if (i != 8)
                {
                    check(eq(result[o], result[i]) && eq(exits[o], exits[i]), "different optimizing level");
                }
            }
        }
        else
        {
            check((cc || eq(result[c], "diagnosed")) && (opt || eq(result[o], "diagnosed")), "unexpected diagnostic result");
            check(!verifier || (opt && eq(result[o + 1], "diagnosed")), "unexpected verification difference");
            check(eq(result[c], result[8]) && eq(result[o], result[9]) &&
                  eq(result[c], result[10]) && eq(result[o], result[11]), "different dialect result");
            if (eq(kind, "constraint") || eq(kind, "warn"))
            {
                check(eq(result[0], "diagnosed") || eq(id, "const-array-of-records"), "check clang");
                check(eq(result[1], "diagnosed") || eq(result[1], "warning"), "check gcc");
            }
        }
        const char* tag = program ? "run" : eq(kind, "policy") ? "policy" : eq(kind, "extension") ? "extension" : "C17";
        count(group(name, tag), cc, opt, cr, orf, strict, verifier);
        count(group("TOTAL", tag), cc, opt, cr, orf, strict, verifier);
        rows = 0;
    }
    check(rows == 0 && units > 0 && !ferror(stdin), "truncated input");
    puts("kind\tfamily\tunits\tcc_miss\topt_miss\tboth_miss\tcc_false_refusal\topt_false_refusal\tstrict_fallback\tverify_only");
    for (unsigned i = 0; i < max_groups && groups[i].kind != NULL; ++i)
    {
        const Count* g = &groups[i];
        printf("%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", g->kind, g->name, g->units, g->miss[0],
               g->miss[1], g->both, g->refused[0], g->refused[1], g->fallback, g->verifier);
    }
    return fflush(stdout) == 0 && !ferror(stdout) ? EXIT_SUCCESS : EXIT_FAILURE;
}
