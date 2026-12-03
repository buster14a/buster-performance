// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdint.h>

extern unsigned char chain_target, *chain_table[];
extern int32_t chain_expected[];
extern uint32_t chain_count;

int main(void)
{
    for (uint32_t i = 0; i < chain_count; ++i)
    {
        uintptr_t expected = (uintptr_t)&chain_target + (uintptr_t)(intptr_t)chain_expected[i];
        if ((uintptr_t)chain_table[i] != expected)
            return 1;
    }
    return 0;
}
