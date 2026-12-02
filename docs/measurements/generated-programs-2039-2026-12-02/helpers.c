// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdint.h>

static uint32_t cell;

uint32_t program_kernel(uint32_t seed)
{
    for (unsigned i = 0; i < 512; ++i)
    {
        __atomic_store_n(&cell, seed, __ATOMIC_RELAXED);
        seed = (__atomic_load_n(&cell, __ATOMIC_RELAXED) + i) * 1664525u;
        seed ^= seed >> 13;
    }
    return seed;
}
