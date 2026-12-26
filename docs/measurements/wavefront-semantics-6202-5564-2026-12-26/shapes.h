// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Injected into scratch copies at the lines specified in REPRODUCE.md.
// These are packed-word partitions. None of them tests C type equality or modifiability.
#include <stdio.h>
#include <stdint.h>

enum
{
    CC_ASSIGN,
    CC_INLINE_ASSIGN,
    CC_STMT,
    CC_INLINE_BIN,
    CC_TERNARY,
    B1_ASSIGN,
    B1_STMT,
    B1_TERNARY,
    BIND,
    SHAPES
};
static const char* const shape_name[SHAPES] = {
    "cc-assign", "cc-inline-assign", "cc-stmt", "cc-inline-bin", "cc-ternary",
    "b1-assign", "b1-stmt", "b1-ternary", "bind",
};
static uint64_t shape_counts[SHAPES][5];
static uint64_t shape_total[SHAPES];

static void shape_pair(unsigned site, uint32_t l, uint32_t r)
{
    // BUSTER_WF_TY_PTR_MASK at c107157f8. Arrays may also set the bits.
    const unsigned ptr = ((l & 0x70u) != 0u) + ((r & 0x70u) != 0u);
    const unsigned bucket = (l | r) < 8u ? 0u : ptr == 2 ? (l == r ? 1u : 2u) : ptr == 1 ? 3u : 4u;
    ++shape_counts[site][bucket];
    ++shape_total[site];
}

static void shape_prev(uint64_t prev)
{
    ++shape_counts[BIND][prev == 0 ? 0 : 1];
    ++shape_total[BIND];
}

static void shape_report(void)
{
    for (unsigned i = 0; i < SHAPES; ++i)
    {
        if (shape_total[i] != 0)
        {
            printf("%s\t%llu", shape_name[i], (unsigned long long)shape_total[i]);
            for (unsigned j = 0; j < 5; ++j)
            {
                printf("\t%llu", (unsigned long long)shape_counts[i][j]);
            }
            putchar('\n');
        }
    }
    fflush(stdout);
}
