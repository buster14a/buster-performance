// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

uint32_t program_kernel(uint32_t seed);

int main(void)
{
    uint32_t checksum = 0x243f6a88u;
    for (uint32_t i = 0; i < 4096; ++i)
    {
        checksum = program_kernel(checksum ^ i);
    }
    printf("%08" PRIx32 "\n", checksum);
    return 0;
}
