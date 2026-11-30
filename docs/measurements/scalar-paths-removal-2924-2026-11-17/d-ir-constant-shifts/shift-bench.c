// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <x86intrin.h>
#include <stdbool.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shift-kernels.h"

enum { SAMPLE_COUNT = 128, ITERATIONS = 4096, ROUNDS = 11 };
static volatile uint64_t sink;

typedef bool (*Shift)(uint32_t, uint32_t, uint32_t, const IrSimdValue[2], IrSimdValue*);
typedef struct ShiftInput
{
    IrSimdValue operands[2];
} ShiftInput;

static uint64_t next_random(uint64_t* seed)
{
    *seed ^= *seed << 13;
    *seed ^= *seed >> 7;
    *seed ^= *seed << 17;
    return *seed;
}

static uint64_t timed(Shift shift, const ShiftInput* inputs, uint32_t op, uint32_t bits, uint32_t width)
{
    unsigned int cpu;
    uint64_t sum = 0;
    _mm_lfence();
    const uint64_t start = __rdtsc();
    _mm_lfence();
    for (uint32_t i = 0; i < ITERATIONS; i += 1)
    {
        IrSimdValue result;
        const bool folded = shift(op, bits, width, inputs[i % SAMPLE_COUNT].operands, &result);
        sum += result.words[0] + folded;
    }
    const uint64_t end = __rdtscp(&cpu);
    _mm_lfence();
    sink = sum;
    return end - start;
}

static bool check(uint32_t op, uint32_t bits, uint32_t width, const IrSimdValue operands[2])
{
    IrSimdValue baseline;
    IrSimdValue candidate;
    return prior_shift(op, bits, width, operands, &baseline) &&
           packed_shift(op, bits, width, operands, &candidate) &&
           memcmp(&baseline, &candidate, sizeof(candidate)) == 0;
}

static bool exhaustive_bytes(void)
{
    for (uint32_t op = IR_SHL; op <= IR_ASHR; op += 1)
    {
        for (uint32_t value = 0; value <= UINT8_MAX; value += 1)
        {
            for (uint32_t amount = 0; amount <= UINT8_MAX; amount += 32)
            {
                IrSimdValue operands[2] = { 0 };
                for (uint32_t lane = 0; lane < 64; lane += 1)
                {
                    ir_simd_lane_write(operands, 8, lane, (lane & 1) == 0 ? value : UINT8_MAX - value);
                    ir_simd_lane_write(operands + 1, 8, lane, (lane & 1) == 0 ? amount + lane / 2 : UINT8_MAX - amount - lane / 2);
                }
                if (!check(op, 512, 8, operands))
                {
                    return false;
                }
            }
        }
    }
    return true;
}

static bool exercise(ShiftInput* inputs, uint32_t op, uint32_t bits, uint32_t width, uint32_t shape)
{
    uint64_t seed = UINT64_C(0xe43378a514aca235);
    for (uint32_t i = 0; i < SAMPLE_COUNT; i += 1)
    {
        for (uint32_t word = 0; word < 8; word += 1)
        {
            inputs[i].operands[0].words[word] = next_random(&seed);
            inputs[i].operands[1].words[word] = next_random(&seed);
        }
        for (uint32_t lane = 0; lane < bits / width; lane += 1)
        {
            const uint64_t counts[] = { 0, 1, width - 1, width, width + 1, UINT64_MAX };
            const uint64_t count = shape == 0 ? (i + lane) % width : shape == 1 ? counts[(i + lane) % 6] : next_random(&seed);
            ir_simd_lane_write(inputs[i].operands + 1, width, lane, count);
        }
        if (!check(op, bits, width, inputs[i].operands))
        {
            fprintf(stderr, "shift mismatch at %" PRIu32 " op, %" PRIu32 " bits, %" PRIu32 " lane, sample %" PRIu32 "\n", op, bits, width, i);
            return false;
        }
    }
    for (uint32_t i = 0; i < ROUNDS; i += 1)
    {
        uint64_t baseline;
        uint64_t candidate;
        if ((i & 1) == 0)
        {
            baseline = timed(prior_shift, inputs, op, bits, width);
            candidate = timed(packed_shift, inputs, op, bits, width);
        }
        else
        {
            candidate = timed(packed_shift, inputs, op, bits, width);
            baseline = timed(prior_shift, inputs, op, bits, width);
        }
        printf("%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu64 ",%" PRIu64 "\n",
               op, bits, width, shape, i, baseline, candidate);
    }
    return true;
}

int main(void)
{
    ShiftInput inputs[SAMPLE_COUNT];
    bool passed = exhaustive_bytes();
    puts("op,vector_bits,lane_bits,count_shape,round,scalar_ticks,packed_ticks");
    for (uint32_t op = IR_SHL; passed && op <= IR_ASHR; op += 1)
    {
        for (uint32_t bits = 128; passed && bits <= 512; bits *= 2)
        {
            for (uint32_t width = 8; passed && width <= 64; width *= 2)
            {
                for (uint32_t shape = 0; passed && shape < 3; shape += 1)
                {
                    passed = exercise(inputs, op, bits, width, shape);
                }
            }
        }
    }
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
