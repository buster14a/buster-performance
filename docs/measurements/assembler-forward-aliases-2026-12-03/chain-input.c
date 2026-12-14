// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int delta(int i)
{
    const int steps[] = { 3, -2, 0 };
    return steps[i % 3];
}

static int prefix_sum(int n)
{
    const int tails[] = { 0, 3, 1 };
    return n / 3 + tails[n % 3];
}

int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    char* end;
    long length = strtol(argv[1], &end, 10);
    if (end == argv[1] || *end || length < 1 || length > (INT32_MAX - 32) / 3)
        return 2;
    int n = (int)length;
    for (int i = 0; i < n; ++i)
    {
        int id;
        if (scanf("%d", &id) != 1 || id < 0 || id >= n)
            return 2;
        printf(".globl chain_%05d\n", id);
    }
    for (int i = 0; i < n; ++i)
    {
        printf(".set chain_%05d, ", i);
        if (i + 1 == n)
            fputs("chain_target", stdout);
        else
            printf("chain_%05d", i + 1);
        printf("%+d\n", delta(i));
    }
    printf(".data\n.zero %d\n.globl chain_target\nchain_target:\n.zero %d\n.balign 8\n.globl chain_table\nchain_table:\n", n + 8, 3 * n + 32);
    for (int i = 0; i < n; ++i)
        printf(".quad chain_%05d\n", i);
    fputs(".globl chain_expected\nchain_expected:\n", stdout);
    for (int i = 0; i < n; ++i)
        printf(".long %d\n", prefix_sum(n) - prefix_sum(i));
    printf(".globl chain_count\nchain_count: .long %d\n.section .note.GNU-stack,\"\",@progbits\n", n);
    return ferror(stdout) != 0;
}
