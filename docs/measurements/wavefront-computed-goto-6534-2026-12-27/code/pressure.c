#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    const unsigned n = argc > 1 ? (unsigned)atoi(argv[1]) : 16u;
    const unsigned opt = argc > 2 ? (unsigned)atoi(argv[2]) : 0u;
    if (n > 30u || n == 0u)
    {
        return 2;
    }
    puts("fn @dispatch(i1, i64, i64) -> i64 [auto] {\nbb0:\n  %0:i1 = param 0\n  %1:i64 = param 1\n  %2:i64 = param 2");
    for (unsigned i = 0u; i < n; i += 1u)
    {
        printf("  %%%u:i64 = add %%%u, %%%u\n", 10u+i, i ? 9u+i : 1u, 2u);
    }
    puts("  cond_br %0, bb1, bb2\nbb1:\n  %3:ptr = blockaddr bb4\n  br bb3\nbb2:\n  %4:ptr = blockaddr bb5\n  br bb3\nbb3:");
    if ((opt & 1u) != 0u)
    {
        puts("  %5:ptr = phi2 %3, %4");
    }
    for (unsigned i = 0u; i < n; i += 1u)
    {
        printf("  %%%u:i64 = phi2 %%%u, %%%u\n", 40u+i, 10u+i, 10u+(i+1u)%n);
    }
    if ((opt & 1u) == 0u)
    {
        puts("  %5:ptr = phi2 %3, %4");
    }
    puts("  indirect_br %5 [bb4, bb5]\nbb4 [addr_taken]:");
    for (unsigned i = 0u; i < n; i += 1u)
    {
        printf("  %%%u:i64 = sub %%%u, %%%u\n", 70u+i, 40u+i, i ? 69u+i : 2u);
    }
    printf("  ret %%%u\nbb5 [addr_taken]:\n", 69u+n);
    if ((opt & 2u) != 0u)
    {
        for (unsigned i = 0u; i < n; i += 1u)
        {
            printf("  %%%u:i64 = mul %%%u, %%%u\n", 100u+i, 40u+i, i ? 99u+i : 1u);
        }
        printf("  ret %%%u\n", 99u+n);
    }
    else
    {
        puts("  ret %40");
    }
    puts("}");
    return ferror(stdout) ? 1 : 0;
}
