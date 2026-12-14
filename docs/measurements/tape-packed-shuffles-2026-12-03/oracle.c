#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "selector-table.h"

int main(void)
{
    uint32_t state = 123456789u;
    for (unsigned int trial = 0; trial < 24; trial++)
    {
        uint32_t words[8];
        for (unsigned int i = 0; i < 8; i++)
        {
            state = state * 1664525u + 1013904223u;
            words[i] = state;
        }
        if (trial == 0)
        {
            static const uint32_t bits[8] = {0u, 0x80000000u, 0x7f800000u, 0xff800000u, 0x7f807755u, 0xffc02345u, 0xffffffffu, 1u};
            memcpy(words, bits, sizeof(words));
        }
        for (unsigned int mask = 0; mask < 4096; mask++)
        {
            unsigned char aligned[80] __attribute__((aligned(16)));
            unsigned char *left = aligned + trial % 16u;
            unsigned char *right = aligned + 32u + (trial * 7u) % 16u;
            unsigned char *out = trial % 3u == 0 ? left : trial % 3u == 1 ? right : aligned + 64u;
            memcpy(left, words, 16);
            memcpy(right, words + 4, 16);
            selectors[mask]((const vector4 *)(const void *)left, (const vector4 *)(const void *)right, (vector4 *)(void *)out);
            uint32_t actual[4]; memcpy(actual, out, 16);
            for (unsigned int lane = 0; lane < 4; lane++)
            {
                const unsigned int index = (mask >> (3u * lane)) & 7u;
                if (actual[lane] != words[index])
                {
                    fprintf(stderr, "trial %u selector %u lane %u expected %08x got %08x\n", trial, mask, lane, words[index], actual[lane]);
                    return 1;
                }
            }
        }
    }
    puts("All 4096 selectors passed 24 payload, alignment and aliasing cases.");
    return 0;
}
