// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdint.h>

typedef struct
{
    uint32_t x;
    uint32_t y;
    uint32_t z;
} Triple;

Triple program_step(Triple input);
