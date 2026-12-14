// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdint.h>

uint32_t program_kernel(uint32_t seed)
{
    uint32_t value = seed;
    for (unsigned i = 0; i < 512; ++i)
    {
        switch ((value ^ i) & 7)
        {
            case 0: value = value * 7u + i; break;
            case 1: value ^= value >> 11; break;
            case 2: value = 0x517cc1b7u - value; break;
            case 3: value ^= value << 13; break;
            case 4: value = (value << 5) | (value >> 27); break;
            case 5: value = (value >> 3) | (value << 29); break;
            default: value += 0x9e3779b9u ^ i; break;
        }
    }
    return value;
}
