// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Same declaration at file scope. Only the demand for the resulting type changes.
#include <stdio.h>
#include <stdlib.h>

typedef struct Member Member;
struct Member
{
    const char* name;
    const char* clause;
    const char* bad;
    const char* ok;
};

static const Member members[] = {
    { "width-large", "6.7.2.1p4", "unsigned k:33;", "unsigned k:32;" },
    { "width-negative", "6.7.2.1p4", "unsigned k:-1;", "unsigned k:1;" },
    { "width-zero", "6.7.2.1p4", "unsigned k:0;", "unsigned :0;" },
    { "width-ice", "6.7.2.1p4", "unsigned k:n;", "unsigned k:sizeof n;" },
    { "width-type", "6.7.2.1p4", "unsigned k:2.5;", "unsigned k:(int)2.5;" },
    { "duplicate", "6.7p3", "int a;", "int b;" },
    { "anonymous", "6.7p3", "struct { int a; };", "struct { int b; };" },
    { "flex-after", "6.7.2.1p3", "int b[]; int c;", "int c; int b[];" },
    { "incomplete-field", "6.7.2.1p3", "struct Q q;", "struct Q *q;" },
    { "recursive", "6.7.2.1p3", "struct S next;", "struct S *next;" },
    { "function", "6.7.2.1p3", "int h(int);", "int (*h)(int);" },
    { "assert", "6.7.10p2-3", "_Static_assert(0, \"bad-record\");", "_Static_assert(1, \"bad-record\");" },
    { "bad-bound", "6.7.6.2p1", "int b[-1];", "int b[1];" },
};

static const char* uses[4][2] = {
    { "unused", "" },
    { "pointer", " struct S *p;" },
    { "size", " int f(void) { return sizeof(struct S); }" },
    { "field", " int f(struct S *p) { return p->a; }" },
};

int main(void)
{
    puts("# family\tid\tC17\tkind\tinvalid unit\tvalid control");
    for (unsigned i = 0; i < sizeof(members) / sizeof(*members); ++i)
    {
        const Member* m = &members[i];
        for (unsigned j = 0; j < sizeof(uses) / sizeof(*uses); ++j)
        {
            printf("record-%s\t%s.%s\t%s\tconstraint", uses[j][0], m->name, uses[j][0], m->clause);
            for (unsigned k = 0; k < 2; ++k)
            {
                printf("\tstruct Q; extern int n; struct S { int a; %s };%s", k ? m->ok : m->bad, uses[j][1]);
            }
            putchar('\n');
        }
    }
    return fflush(stdout) == 0 && !ferror(stdout) ? EXIT_SUCCESS : EXIT_FAILURE;
}
