// Compare the emitted instruction sequences for #2700. Each invocation runs one sequence on one core.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define RUN(name, op) \
static __attribute__((noinline)) uint64_t name(uint64_t x, uint64_t y, unsigned n) \
{ \
    __asm__ volatile(".p2align 5\n1:\n.rept 32\n" op "\n.endr\nsubl $1,%k[n]\njnz 1b" \
                     : [x] "+&r"(x), [n] "+&r"(n) : [y] "r"(y) : "cc"); \
    return x; \
}
RUN(base2, "leaq (%[x],%[y],2),%[x]\naddq $12,%[x]")
RUN(fold2, "leaq 12(%[x],%[y],2),%[x]")
RUN(base4, "leaq (%[x],%[y],4),%[x]\naddq $12,%[x]")
RUN(fold4, "leaq 12(%[x],%[y],4),%[x]")
RUN(base8, "leaq (%[x],%[y],8),%[x]\naddq $12,%[x]")
RUN(fold8, "leaq 12(%[x],%[y],8),%[x]")
RUN(idx2, "shlq $1,%[x]\nleaq 12(%[x]),%[x]")
RUN(sib2, "leaq 12(%[x],%[x]),%[x]")
RUN(idx4, "shlq $2,%[x]\nleaq 12(%[x]),%[x]")
RUN(sib4, "leaq 12(,%[x],4),%[x]")
RUN(idx8, "shlq $3,%[x]\nleaq 12(%[x]),%[x]")
RUN(sib8, "leaq 12(,%[x],8),%[x]")
RUN(index2, "leaq 12(,%[x],2),%[x]")
int main(int argc, char **argv)
{
    uint64_t (*const cases[])(uint64_t,uint64_t,unsigned) = {base2,fold2,base4,fold4,base8,fold8,idx2,sib2,idx4,sib4,idx8,sib8,index2};
    unsigned k = argc == 2 ? (unsigned)strtoul(argv[1],0,10) : 13;
    if (k >= 13) return 1;
    printf("%llu\n", (unsigned long long)cases[k](13,7,4000000));
    return 0;
}
