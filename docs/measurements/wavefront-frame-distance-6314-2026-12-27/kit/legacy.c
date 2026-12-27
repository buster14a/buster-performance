// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Sensitivity check only. GNU objdump -dw --no-show-raw-insn can decode
// inline jump tables as instructions. Keep this apart from the census.
#define BUSTER_FRAME_LIBRARY
#include "census.c"

int main(void)
{
    char line[4096];
    uint32_t* const depth = allocate(1000000, sizeof(*depth));
    uint32_t* const freq = allocate(1000000, sizeof(*freq));
    uint32_t n = 0;
    Counts c = { 0 };
    bool done = false;
    while (!done)
    {
        done = fgets(line, sizeof(line), stdin) == NULL;
        if (done || strstr(line, ">:") != NULL)
        {
            qsort(depth, n, sizeof(*depth), compare_u32);
            for (uint32_t m = 0; m < 3; m += 1)
            {
                c.top[m] += residual(depth, n, freq, m);
            }
            n = 0;
        }
        else
        {
            char* const base = strstr(line, "(%rbp)");
            if (base != NULL)
            {
                char* p = base;
                while (p > line && wf_obj_hex_digit(p[-1]) < 16)
                {
                    p -= 1;
                }
                if (p - line >= 3 && memcmp(p - 3, "-0x", 3) == 0)
                {
                    const uint32_t value = (uint32_t)strtoul(p, NULL, 16);
                    require(value != 0 && n < 1000000, "offset range", n);
                    depth[n++] = value;
                    c.negative += 1;
                    c.deep += value > 128;
                }
            }
        }
    }
    require(!ferror(stdin) && c.negative > 0, "input", 0);
    printf("%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
           c.negative, c.deep, c.top[0], c.top[1], c.top[2]);
    free(depth);
    free(freq);
    return EXIT_SUCCESS;
}
