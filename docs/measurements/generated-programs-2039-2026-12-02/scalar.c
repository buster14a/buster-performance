// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdint.h>

uint32_t program_kernel(uint32_t seed)
{
    uint32_t x = seed;
    uint32_t y = 0x9e3779b9u;
    for (unsigned i = 0; i < 512; ++i)
    {
        x = x * 1664525u + y;
        y ^= (x << 9) | (x >> 23);
    }
    return x ^ y;
}
