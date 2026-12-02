// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "calls.h"

Triple program_step(Triple input)
{
    Triple result = {input.y + input.z, input.x ^ (input.z >> 11), input.x * 17u + input.y};
    return result;
}
