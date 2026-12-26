// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdio.h>
unsigned checksum(void);
int main(void)
{
    printf("%u\n", checksum());
    return 0;
}
