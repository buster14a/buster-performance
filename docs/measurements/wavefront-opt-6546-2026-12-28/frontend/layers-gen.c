// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Every subset of may_alias layers on a chain of pointer typedefs.
// The leading bit in id marks the number of loads. Bits below it
// describe the integer and its pointers from the inside out.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void generate(unsigned id, unsigned pointers)
{
    for (unsigned i = 0; i <= pointers; i += 1)
    {
        if (i == 0) printf("typedef int ");
        else printf("typedef T%u_%u *", id, i - 1);
        printf("T%u_%u%s;\n", id, i, (id >> i & 1) ? " __attribute__((may_alias))" : "");
    }
    printf("typedef T%u_%u T%u;\n", id, pointers, id);
    printf("extern T%u g%u, *p%u;\n", id, id, id);
    printf("extern T%u r%u(void);\n", id, id);
    printf("struct S%u { T%u value; };\n", id, id);
    char stars[16];
    memset(stars, '*', pointers + 1);
    stars[pointers + 1] = '\0';
    printf("int f%04u0(T%u *x) { return %sx; }\n", id, id, stars);
    printf("int f%04u1(__typeof__(g%u) *x) { return %sx; }\n", id, id, stars);
    printf("int f%04u2(struct S%u *x) { return %sx->value; }\n", id, id, stars + 1);
    printf("int f%04u3(void) { return %sg%u; }\n", id, stars + 1, id);
    printf("int f%04u4(__typeof__(*p%u) *x) { return %sx; }\n", id, id, stars);
    printf("int f%04u5(__typeof__(&g%u) x) { return %sx; }\n", id, id, stars);
    printf("int f%04u6(_Atomic(T%u) *x) { return %sx; }\n", id, id, stars);
    printf("int f%04u7(T%u (*x)[2]) { return %s(*x)[1]; }\n", id, id, stars + 1);
    printf("int f%04u8(__typeof__(((struct S%u*)0)->value) *x) { return %sx; }\n", id, id, stars);
    printf("int f%04u9(__typeof__(r%u()) *x) { return %sx; }\n", id, id, stars);
}

int main(int argc, char** argv)
{
    int lo = argc == 3 ? atoi(argv[1]) : 0;
    int hi = argc == 3 ? atoi(argv[2]) : 6;
    if (lo < 0 || hi < lo || hi > 11) return 1;
    for (unsigned depth = lo; depth <= (unsigned)hi; ++depth)
    {
        unsigned mark = 2u << depth;
        for (unsigned id = mark; id < mark * 2; ++id) generate(id, depth);
    }
    return !!ferror(stdout);
}
