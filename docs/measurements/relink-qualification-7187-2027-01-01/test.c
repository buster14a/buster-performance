// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// In-memory arithmetic and input-mapping fixtures only. No raw streams or
// binary launches. Keep all generated tables apart from the observations.
#define main read_block
#include "decide.c"
#undef main

static void fill(Record* r, int lower)
{
    for (int a = 0; a < BUSTER_ARMS; a += 1)
    {
        for (int k = 0; k < BUSTER_REPEATS; k += 1)
        {
            // Alternation puts 99 and 100 at the two middle ranks. Exactly
            // one reference is lower, or the candidate itself is lower.
            r->samples[0][a][k] = 100 - (a == lower && k % 2);
        }
    }
}

int main(void)
{
    Record r = { 0 };
    int rows = 0;
    for (int j = 0; j < BUSTER_SOURCES; j += 1)
    {
        for (int a = 0; a < BUSTER_ARMS; a += 1)
        {
            for (int k = 0; k < BUSTER_REPEATS; k += 1)
            {
                r.samples[j][a][k] = 100;
            }
        }
    }
    test_boundary();
    for (int block = 0; block <= BUSTER_GROUPS; block += 1)
    {
        Group batch[BUSTER_GROUPS] = { 0 };
        int count = groups(block, batch);
        for (int i = 0; i < count; i += 1)
        {
            const Group* group = &batch[i];
            for (int j = 0; j < group->count; j += 1)
            {
                bool miss = summarize(&r, block, group, j);
                check(!miss, "tie across six arms");
                rows += 1;
            }
        }
        if (block == BUSTER_GROUPS)
        {
            for (int a = 0; a < BUSTER_ARMS; a += 1)
            {
                fill(&r, a);
                bool miss = summarize(&r, block, &batch[1], 0);
                check(miss == (a != BUSTER_CANDIDATE), "incorrect veto");
            }
        }
    }
    check(rows == 3886 && !fflush(stdout), "synthetic table");
    return 0;
}
