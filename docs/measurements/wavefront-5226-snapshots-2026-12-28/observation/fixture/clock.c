// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "before.c"
#include "between.c"
#include "after.c"

int main(void)
{
    a[1] = 4;
    b[1] = 3;
    b[2] = 8;
    return before() == 7 && between() == 24 && after() == 40 ? 0 : 1;
}
