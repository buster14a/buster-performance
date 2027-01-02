// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Separate audit of two cases. Read 5x28 control counts then 28 candidate
// counts from stdin. Visit every required placement, using neither the
// study's DP nor its binomial weights nor its nesting shortcut.
#include <stdio.h>
#include <stdlib.h>

static int x[28];
static double med[5];
static double mean[5];

typedef struct Tally Tally;
struct Tally
{
    int n;
    int missed[3][7];
};

static int compare(const void* a, const void* b)
{
    return *(const int*)a - *(const int*)b;
}

static void audit(unsigned mask, Tally* t)
{
    int sum = 0;
    int high = 0;
    int oldest = 0;
    int ring[7] = { 0 };
    int window = 0;
    int hist[4] = { 0 };
    int base = x[0];
    for (int i = 1; i < 28; i += 1)
    {
        if (x[i] < base)
        {
            base = x[i];
        }
    }
    for (int i = 0; i < 28; i += 1)
    {
        int value = x[i] + ((mask >> i) & 1);
        hist[value - base] += 1;
        sum += value;
        window += value - ring[oldest];
        ring[oldest] = value;
        oldest = (oldest + 1) % 7;
        if (window > high)
        {
            high = window;
        }
    }
    int below = 0;
    int ranks = 0;
    for (int j = 0; j < 4; j += 1)
    {
        for (int pos = 14; pos <= 15; pos += 1)
        {
            if (below < pos && below + hist[j] >= pos)
            {
                ranks += base + j;
            }
        }
        below += hist[j];
    }
    t->n += 1;
    int misses[3] = { 0 };
    for (int a = 0; a < 5; a += 1)
    {
        // Fractions are multiples of 1/28. Allow for floating point ties.
        int global = sum / 28.0 - mean[a] <= 0.50000001;
        int local = high / 7.0 - mean[a] <= 1.00000001;
        int row[] = { ranks / 2.0 <= med[a], global, local && global };
        for (int m = 0; m < 3; m += 1)
        {
            misses[m] += row[m];
            t->missed[m][a] += row[m];
        }
    }
    for (int m = 0; m < 3; m += 1)
    {
        t->missed[m][5] += misses[m] == 5;
        t->missed[m][6] += misses[m] > 0;
    }
}

int main(void)
{
    for (int a = 0; a < 6; a += 1)
    {
        int sum = 0;
        int sorted[28];
        for (int i = 0; i < 28; i += 1)
        {
            if (scanf("%d", &x[i]) != 1 || x[i] < 1 || x[i] > 9999)
            {
                exit(2);
            }
            sorted[i] = x[i];
            sum += x[i];
        }
        qsort(sorted, 28, sizeof(int), compare);
        if (a < 5)
        {
            med[a] = (sorted[13] + sorted[14]) / 2.0;
            mean[a] = sum / 28.0;
        }
        else if (sorted[27] - sorted[0] > 2)
        {
            exit(2);
        }
    }
    for (int k = 7; k <= 28; k += 7)
    {
        Tally t[2] = { 0 };
        unsigned first = ((unsigned)1 << k) - 1;
        unsigned limit = (unsigned)1 << 28;
        for (unsigned word = first; word < limit;)
        {
            unsigned bit = word & -word;
            int split = word != first * bit;
            audit(word, &t[split]);
            // Next larger word with the same number of set bits.
            unsigned next = word + bit;
            word = next | (((word ^ next) >> 2) / bit);
        }
        for (int m = 0; m < 3; m += 1)
        {
            for (int split = 0; split < (k == 28 ? 1 : 2); split += 1)
            {
                printf("%d", t[split].n);
                for (int a = 0; a < 7; a += 1)
                {
                    printf("\t%d", t[split].missed[m][a]);
                }
                putchar('\n');
            }
        }
    }
    return fflush(stdout) != 0;
}
