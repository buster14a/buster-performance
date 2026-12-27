// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Collapse paired fresh processes, retaining both orders and the slowest pair.
// The interval is loader + check (including dlopen for B), not the compiler's.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>

typedef struct
{
    char name[16], hash[17];
    unsigned count, bytes, seen, faster, n[2];
    double full[2], check[2], digest[2], saved[2], low, high;
} Corpus;

static void require(bool good)
{
    if (!good)
    {
        fputs("profile: inconsistent measurements\n", stderr);
        exit(2);
    }
}

int main(void)
{
    Corpus cs[8] = { 0 };
    size_t names = 0;
    char line[512];
    require(fgets(line, sizeof(line), stdin) != NULL);
    while (fgets(line, sizeof(line), stdin))
    {
        unsigned pad, n, bytes;
        char name[16], order[3], hash[17];
        double load[2], check[2], digest[2];
        require(sscanf(line, "%u %15s %2s %u %u %16s %lf %lf %lf %lf %lf %lf",
                       &pad, name, order, &n, &bytes, hash, load, check, digest, load + 1, check + 1, digest + 1) == 12);
        require(pad < 8 && strlen(hash) == 16 && n && bytes && (!strcmp(order, "AB") || !strcmp(order, "BA")));
        size_t k = 0;
        while (k < names && strcmp(cs[k].name, name))
        {
            k++;
        }
        require(k < 8);
        Corpus* c = cs + k;
        if (k == names)
        {
            names++;
            strcpy(c->name, name);
            strcpy(c->hash, hash);
            c->count = n;
            c->bytes = bytes;
        }
        const unsigned bit = 1u << pad;
        require(c->count == n && c->bytes == bytes && !strcmp(c->hash, hash) && !(c->seen & bit));
        for (size_t j = 0; j < 2; j++)
        {
            require(0 < digest[j] && digest[j] <= check[j] && check[j] <= load[j] && load[j] < 1e10);
            c->full[j] += load[j];
            c->check[j] += check[j];
            c->digest[j] += digest[j];
        }
        const int reverse = order[0] == 'B';
        const double delta = load[0] - load[1];
        c->low = c->seen ? fmin(c->low, delta) : delta;
        c->high = c->seen ? fmax(c->high, delta) : delta;
        c->saved[reverse] += delta;
        c->n[reverse]++;
        c->faster += delta > 0;
        c->seen |= bit;
    }
    require(!ferror(stdin) && names == 8);
    puts("corpus\tmean_delta_ns\tAB_mean_ns\tBA_mean_ns\tmin_delta_ns\tmax_delta_ns\tB_faster\tdigests\tbytes\tA_load_ns\tB_load_ns\tA_check_ns\tB_check_ns\tA_digest_ns\tB_digest_ns");
    for (size_t i = 0; i < names; i++)
    {
        const Corpus* c = cs + i;
        require(c->seen == 255 && c->n[0] == 4 && c->n[1] == 4);
        printf("%s\t%.3f\t%.3f\t%.3f\t%.0f\t%.0f\t%u\t%u\t%u\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\n",
               c->name, (c->full[0] - c->full[1]) / 8, c->saved[0] / 4, c->saved[1] / 4, c->low, c->high,
               c->faster, c->count * 8, c->bytes * 8, c->full[0], c->full[1], c->check[0], c->check[1], c->digest[0], c->digest[1]);
    }
    return fflush(stdout) ? 2 : 0;
}
