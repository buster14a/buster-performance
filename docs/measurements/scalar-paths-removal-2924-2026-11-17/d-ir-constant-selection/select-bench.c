// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <x86intrin.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "select-kernels.h"

enum { SAMPLE_COUNT = 128, ITERATIONS = 4096, ROUNDS = 11 };
static volatile uint64_t sink;

typedef void (*Select)(uint32_t, uint32_t, const IrSimdValue[3], IrSimdValue*);
typedef struct SelectionInput
{
    IrSimdValue operands[3];
} SelectionInput;

static uint64_t next_random(uint64_t* seed)
{
    *seed ^= *seed << 13;
    *seed ^= *seed >> 7;
    *seed ^= *seed << 17;
    return *seed;
}

static uint64_t timed(Select select, const SelectionInput* inputs, uint32_t bits, uint32_t width)
{
    uint64_t sum = 0;
    unsigned int cpu;
    _mm_lfence();
    const uint64_t start = __rdtsc();
    _mm_lfence();
    for (uint32_t i = 0; i < ITERATIONS; i += 1)
    {
        IrSimdValue result;
        select(bits, width, inputs[i % SAMPLE_COUNT].operands, &result);
        sum += result.words[0];
    }
    const uint64_t end = __rdtscp(&cpu);
    _mm_lfence();
    sink = sum;
    return end - start;
}

static int exercise(SelectionInput* inputs, uint32_t bits, uint32_t width, uint32_t mask_kind, uint32_t offset)
{
    uint64_t seed = UINT64_C(0xb674f80eafd18d23);
    for (uint32_t i = 0; i < SAMPLE_COUNT; i += 1)
    {
        const uint64_t masks[] = { 0, UINT64_MAX, UINT64_C(0xaaaaaaaaaaaaaaaa), next_random(&seed) };
        inputs[i].operands[0].words[0] = masks[mask_kind];
        for (uint32_t operand = 1; operand <= 2; operand += 1)
        {
            for (uint32_t word = 0; word < 8; word += 1)
            {
                inputs[i].operands[operand].words[word] = next_random(&seed);
            }
        }
        IrSimdValue baseline;
        IrSimdValue candidate;
        prior_select(bits, width, inputs[i].operands, &baseline);
        packed_select(bits, width, inputs[i].operands, &candidate);
        if (memcmp(&baseline, &candidate, sizeof(candidate)) != 0)
        {
            fprintf(stderr, "select mismatch at %" PRIu32 " bits, %" PRIu32 " lane, mask %" PRIu32 ", sample %" PRIu32 "\n",
                    bits, width, mask_kind, i);
            return 1;
        }
    }
    for (uint32_t i = 0; i < ROUNDS; i += 1)
    {
        uint64_t baseline;
        uint64_t candidate;
        if ((i & 1) == 0)
        {
            baseline = timed(prior_select, inputs, bits, width);
            candidate = timed(packed_select, inputs, bits, width);
        }
        else
        {
            candidate = timed(packed_select, inputs, bits, width);
            baseline = timed(prior_select, inputs, bits, width);
        }
        printf("%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu64 ",%" PRIu64 "\n",
               bits, width, mask_kind, offset, i, baseline, candidate);
    }
    return 0;
}

int main(void)
{
    uint8_t* buffer = aligned_alloc(64, sizeof(SelectionInput) * SAMPLE_COUNT + 64);
    if (buffer == NULL)
    {
        return EXIT_FAILURE;
    }
    static const uint32_t offsets[] = { 0, 8, 48 };
    puts("vector_bits,lane_bits,mask_kind,offset,round,scalar_ticks,packed_ticks");
    for (uint32_t bits = 128; bits <= 512; bits *= 2)
    {
        for (uint32_t width = 8; width <= 64; width *= 2)
        {
            for (uint32_t kind = 0; kind < 4; kind += 1)
            {
                for (size_t placement = 0; placement < sizeof(offsets) / sizeof(offsets[0]); placement += 1)
                {
                    const uint32_t offset = offsets[placement];
                    if (exercise((SelectionInput*)(void*)(buffer + offset), bits, width, kind, offset) != 0)
                    {
                        free(buffer);
                        return EXIT_FAILURE;
                    }
                }
            }
        }
    }
    free(buffer);
    return EXIT_SUCCESS;
}
