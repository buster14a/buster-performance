// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Group the additional 64 placements by each symbol's offset within a cache line.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

int main(void)
{
    FILE* file = fopen("data/extra.layouts.tsv", "r");
    char line[512];
    int k;
    double ms[72][2] = { 0 };
    if (!file)
    {
        exit(1);
    }
    while (fgets(line, sizeof(line), file))
    {
        double base;
        double head;
        if (sscanf(line, "calls ms %d %lf %lf", &k, &base, &head) == 3 && k >= 0 && k < 72)
        {
            ms[k][0] = base;
            ms[k][1] = head;
        }
    }
    fclose(file);
    const char* names[] = { "luaV_execute", "luaD_precall", "luaD_poscall" };
    double total[2][3][4] = { 0 };
    int count[2][3][4] = { 0 };
    int fast[2][3][4] = { 0 };
    char arm[16];
    char symbol[64];
    unsigned long pc;
    unsigned long size;
    int rows = 0;
    while (scanf("%15s%d%63s%lx%lx", arm, &k, symbol, &pc, &size) == 5)
    {
        if (k >= 8 && k < 72)
        {
            const int a = strcmp(arm, "head") == 0;
            const int off = (int)(pc % 64) / 16;
            for (int j = 0; j < 3; j += 1)
            {
                if (!strcmp(symbol, names[j]) && pc % 16 == 0 && ms[k][a] > 0)
                {
                    total[a][j][off] += log(ms[k][a]);
                    count[a][j][off] += 1;
                    fast[a][j][off] += ms[k][a] < 22.8;
                    rows += 1;
                }
            }
        }
    }
    if (rows != 64 * 2 * 3)
    {
        exit(1);
    }
    puts("arm\tsymbol\taddress_mod_64\tlayouts\tunder_22.8ms\tgeomean_ms");
    for (int j = 0; j < 3; j += 1)
    {
        for (int a = 0; a < 2; a += 1)
        {
            for (int off = 0; off < 4; off += 1)
            {
                const int n = count[a][j][off];
                if (n > 0)
                {
                    printf("%s\t%s\t%d\t%d\t%d\t%.6f\n", a ? "head" : "base", names[j], off * 16, n, fast[a][j][off], exp(total[a][j][off] / n));
                }
            }
        }
    }
    return 0;
}
