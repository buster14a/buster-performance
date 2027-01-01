// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// In-memory fixtures only. No compiler under test is launched.
#define main read_block
#include "decide.c"
#undef main

int main(void)
{
    test_boundary();
    int m[BUSTER_ARMS] = { 278, 282, 278, 282, 276, 276, 275 };
    check(!rejected(m, true), "guard must allow a win over both original private builds");
    m[4] = 278;
    m[5] = 277;
    check(rejected(m, true) && !rejected(m, false), "138.5 is too high on 00129");
    m[5] = 276;
    m[0] = 276;
    check(rejected(m, true) && !rejected(m, false), "tie with t4p");
    m[0] = 278;
    m[2] = 276;
    check(rejected(m, true) && !rejected(m, false), "tie with t5p");
    for (int b = 0; b < 2; b += 1)
    {
        Group batch[BUSTER_GROUPS] = { 0 };
        int n = groups(b, batch);
        int rows = 0;
        for (int i = 0; i < n; i += 1)
        {
            for (int j = 0; j < batch[i].count; j += 1)
            {
                printf("%d\t%d\t%d\t%05d.c\n", b, batch[i].level, batch[i].pad, batch[i].inputs[j]);
                rows += 1;
            }
        }
        check(rows == (b ? 350 : 5) && arm_count(b) == (b ? 6 : 7), "coverage");
    }
    check(!fflush(stdout), "flush");
    return 0;
}
