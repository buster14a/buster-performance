// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdint.h>

typedef uint32_t Vector __attribute__((vector_size(16)));

uint32_t program_kernel(uint32_t seed)
{
    Vector x = {seed, seed + 1, seed + 2, seed + 3};
    Vector multiplier = {3, 5, 7, 9};
    Vector bias = {31, 127, 511, 2047};
    for (unsigned i = 0; i < 512; ++i)
    {
        x = x * multiplier + bias;
        x = x ^ (x >> 13);
    }
    return x[0] ^ x[1] ^ x[2] ^ x[3];
}
