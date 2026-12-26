// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Cross each single fault and its control with different demands on the same tokens.
#include <stdio.h>
#include <stdlib.h>

typedef struct Fault Fault;
struct Fault
{
    const char* name;
    const char* clause;
    const char* bad;
    const char* ok;
};

typedef struct Site Site;
struct Site
{
    const char* name;
    const char* prefix;
    const char* open;
    const char* close;
};

static const Fault faults[] = {
    { "arity", "6.5.2.2p2", "g(1)", "g()" },
    { "member", "6.5.2.3p1", "s.missing", "s.w" },
    { "address", "6.5.3.2p1", "!!(&s.v)", "!!(&s.w)" },
    { "incomplete", "6.5.3.4p1", "(int)sizeof(struct Q)", "(int)sizeof(struct S)" },
    { "name", "6.5.1p2+fn94", "missing", "x" },
    { "remainder", "6.5.5p2", "x % 1.0", "x % 1" },
    { "assign", "6.5.16p2", "(k = 2)", "(x = 2)" },
    { "index", "6.5.2.1p1", "a[0.5]", "a[0]" },
    { "duptype", "6.5.1.1p2", "_Generic(1, int: 1, int: 2)", "_Generic(1, int: 1, long: 2)" },
    { "join", "6.5.15p3", "(1 ? s : x)", "(1 ? s.w : x)" },
};

static const Site sites[] = {
    { "live", "", "return ", "; }" },
    { "sizeof", "", "return (int)sizeof(", "); }" },
    { "generic-key", "", "return _Generic((", "), int: 1, default: 2); }" },
    { "generic-live", "", "return _Generic(1, int: (", "), default: 0); }" },
    { "generic-dead", "", "return _Generic(1, int: 0, default: (", ")); }" },
    { "and", "", "return 0 && (", "); }" },
    { "cond", "", "return 1 ? 0 : (", "); }" },
    { "if", "", "if (0) { return ", "; } return 0; }" },
    { "after-return", "", "return 0; return ", "; }" },
    { "unused", "static inline ", "return ", "; }" },
    { "forced", "static inline ", "return ", "; } int force(void) { return f(); }" },
};

static void unit(const Site* s, const char* arg)
{
    printf("struct Q; struct S { unsigned v:3; int w; }; int g(void) { return 1; } "
           "%sint f(void) { struct S s = {1, 2}; int x = 1, a[1] = {1}; const int k = 1; %s%s%s",
           s->prefix, s->open, arg, s->close);
}

int main(void)
{
    puts("# family\tid\tC17\tkind\tinvalid unit\tvalid control");
    for (unsigned i = 0; i < sizeof(faults) / sizeof(*faults); ++i)
    {
        const Fault* f = &faults[i];
        for (unsigned j = 0; j < sizeof(sites) / sizeof(*sites); ++j)
        {
            const Site* s = &sites[j];
            printf("context-%s\t%s.%s\t%s\tconstraint\t", s->name, f->name, s->name, f->clause);
            unit(s, f->bad);
            putchar('\t');
            unit(s, f->ok);
            putchar('\n');
        }
    }
    return fflush(stdout) == 0 && !ferror(stdout) ? EXIT_SUCCESS : EXIT_FAILURE;
}
