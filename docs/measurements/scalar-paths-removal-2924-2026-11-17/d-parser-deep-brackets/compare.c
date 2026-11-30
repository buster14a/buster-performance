// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <x86intrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kernels.h"

enum { PACKET = 64, CAPACITY = 512, ROUNDS = 9, ITERATIONS = 12000, CASES = 4 };
static const int8_t deltas[128] = { 0, 1, -1 };
static volatile uint64_t sink;

typedef struct Output
{
    uint32_t enclosing[CAPACITY];
    uint32_t stack[CAPACITY + PACKET];
    ParseBracketBlock blocks[CAPACITY / PACKET + 1];
} Output;

typedef bool (*Kernel)(const uint8_t*, const int8_t*, uint32_t, uint32_t*, uint32_t*, ParseBracketBlock*);

static uint32_t random_word(uint32_t* state)
{
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state;
}

static void reset(Output* output)
{
    memset(output, 0, sizeof(*output));
    memset(output->stack, 255, PACKET * sizeof(uint32_t));
}

static bool same(const uint8_t* codes, uint32_t count, Output* parent, Output* head)
{
    reset(parent);
    reset(head);
    const bool original = parse_brackets_parent(codes, deltas, count, parent->enclosing, parent->stack + PACKET, parent->blocks);
    const bool replacement = parse_brackets_avx512(codes, deltas, count, head->enclosing, head->stack + PACKET, head->blocks);
    const size_t blocks = (count + PACKET - 1) / PACKET;
    const bool equal = original == replacement && memcmp(parent->enclosing, head->enclosing, count * sizeof(uint32_t)) == 0 &&
                       memcmp(parent->blocks, head->blocks, blocks * sizeof(ParseBracketBlock)) == 0;
    return equal;
}

static void shape(uint8_t* codes, uint32_t case_id, uint32_t live, uint32_t random)
{
    memset(codes, 0, CAPACITY);
    const uint32_t base = case_id == 1 || case_id == 3 ? 16 : 48;
    memset(codes + (PACKET - base), 1, base);
    if (case_id == 0)
    {
        memset(codes + PACKET, 2, live < base ? live : base);
        const uint32_t opens = live > base ? (live - base) / 2 : 0;
        memset(codes + PACKET + live - opens, 1, opens);
    }
    else if (case_id == 1)
    {
        memset(codes + PACKET, 2, live);
    }
    else
    {
        memset(codes + PACKET, 2, 16);
        for (uint32_t i = case_id == 2 ? 17 : 16; i < live; i += 1)
        {
            codes[PACKET + i] = (uint8_t)(random_word(&random) % 3);
        }
    }
}

static uint64_t time_kernel(Kernel kernel, const uint8_t* codes, uint32_t count, Output* output)
{
    uint64_t sum = 0;
    unsigned int cpu;
    _mm_lfence();
    const uint64_t start = __rdtsc();
    _mm_lfence();
    for (uint32_t call = 0; call < ITERATIONS; call += 1)
    {
        const bool balanced = kernel(codes, deltas, count, output->enclosing, output->stack + PACKET, output->blocks);
        sum += balanced + output->enclosing[count - 1];
    }
    const uint64_t stop = __rdtscp(&cpu);
    _mm_lfence();
    sink = sum;
    return stop - start;
}

int main(void)
{
    parse_shifts_init();
    Output parent;
    Output head;
    uint8_t codes[CAPACITY];
    for (uint32_t width = 17; width <= 64; width += 1)
    {
        for (uint32_t case_id = 0; case_id < CASES; case_id += 1)
        {
            for (uint32_t seed = 1; seed <= 4096; seed += 1)
            {
                shape(codes, case_id, width, seed);
                if (!same(codes, PACKET + width, &parent, &head))
                {
                    for (uint32_t i = PACKET; i < PACKET + width; i += 1)
                    {
                        if (parent.enclosing[i] != head.enclosing[i])
                        {
                            fprintf(stderr, "lane %u parent %u head %u\n", i, parent.enclosing[i], head.enclosing[i]);
                        }
                    }
                    fprintf(stderr, "mismatch in width %u case %u seed %u\n", width, case_id, seed);
                    return EXIT_FAILURE;
                }
            }
        }
    }
    puts("width,shape,round,parent_ticks,head_ticks");
    for (uint32_t width = 17; width <= 64; width += 1)
    {
        for (uint32_t case_id = 0; case_id < CASES; case_id += 1)
        {
            shape(codes, case_id, width, 1099);
            for (uint32_t round = 0; round < ROUNDS; round += 1)
            {
                uint64_t old_ticks;
                uint64_t new_ticks;
                if ((round & 1) == 0)
                {
                    old_ticks = time_kernel(parse_brackets_parent, codes, PACKET + width, &parent);
                    new_ticks = time_kernel(parse_brackets_avx512, codes, PACKET + width, &head);
                }
                else
                {
                    new_ticks = time_kernel(parse_brackets_avx512, codes, PACKET + width, &head);
                    old_ticks = time_kernel(parse_brackets_parent, codes, PACKET + width, &parent);
                }
                printf("%u,%u,%u,%" PRIu64 ",%" PRIu64 "\n", width, case_id, round, old_ticks, new_ticks);
            }
        }
    }
    return EXIT_SUCCESS;
}
