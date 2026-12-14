// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "calls.h"

uint32_t program_kernel(uint32_t seed)
{
    Triple input = {seed, seed ^ 0x9e3779b9u, seed + 17};
    for (unsigned i = 0; i < 512; ++i)
    {
        input = program_step(input);
    }
    return input.x ^ input.y ^ input.z;
}
