// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdio.h>
extern int exercise(int);
int block_target(int x)
{
    return x-2;
}
int main(void)
{
    printf("%d %d %d\n",exercise(-1),exercise(0),exercise(11));
    return 0;
}
