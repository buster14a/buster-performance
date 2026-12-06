#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <x86intrin.h>

#include "rows.inc"

enum
{
    COPIES = 16,
    MOST = 256,
    REPEATS = 7,
    CAPACITY = 16 * MOST + 128,
};

typedef struct Fixture Fixture;
struct Fixture
{
    UnwindFunction function;
    EmissionFrameRow rows[MOST];
    uint8_t bytes[CAPACITY];
    uint64_t start;
};

static Fixture fixtures[COPIES];

static const uint8_t ops[][12] = {
    { EMISSION_FRAME_CFA_OFFSET, EMISSION_FRAME_OFFSET, EMISSION_FRAME_CFA_OFFSET, EMISSION_FRAME_OFFSET, EMISSION_FRAME_CFA_OFFSET,
      EMISSION_FRAME_CFA_OFFSET, EMISSION_FRAME_RESTORE, EMISSION_FRAME_CFA_OFFSET, EMISSION_FRAME_RESTORE, EMISSION_FRAME_CFA_OFFSET,
      EMISSION_FRAME_OFFSET, EMISSION_FRAME_RESTORE },
    { EMISSION_FRAME_CFA_OFFSET, EMISSION_FRAME_OFFSET, EMISSION_FRAME_CFA, EMISSION_FRAME_OFFSET, EMISSION_FRAME_REMEMBER_STATE,
      EMISSION_FRAME_RESTORE, EMISSION_FRAME_CFA, EMISSION_FRAME_RESTORE, EMISSION_FRAME_RESTORE_STATE, EMISSION_FRAME_CFA,
      EMISSION_FRAME_CFA, EMISSION_FRAME_CFA_OFFSET },
    { EMISSION_FRAME_REMEMBER_STATE, EMISSION_FRAME_CFA, EMISSION_FRAME_REMEMBER_STATE, EMISSION_FRAME_REGISTER,
      EMISSION_FRAME_OFFSET, EMISSION_FRAME_SAME_VALUE, EMISSION_FRAME_RESTORE_STATE, EMISSION_FRAME_UNDEFINED, EMISSION_FRAME_RESTORE_STATE,
      EMISSION_FRAME_CFA_OFFSET, EMISSION_FRAME_OFFSET, EMISSION_FRAME_RESTORE },
    { EMISSION_FRAME_CFA, EMISSION_FRAME_OFFSET, EMISSION_FRAME_CFA_OFFSET, EMISSION_FRAME_CFA, EMISSION_FRAME_OFFSET, EMISSION_FRAME_SAME_VALUE,
      EMISSION_FRAME_OFFSET, EMISSION_FRAME_RESTORE, EMISSION_FRAME_CFA_OFFSET, EMISSION_FRAME_UNDEFINED, EMISSION_FRAME_OFFSET, EMISSION_FRAME_CFA },
};

static void setup(Fixture* fixture, uint32_t count, uint32_t placement, uint32_t shape)
{
    static const uint32_t deltas[] = { 0, 1, 63, 64, 255, 256, 65535, 65536 };
    static const uint16_t registers[] = { 3, 6, 12, 13, 14, 15, 17, 31, 32, 67, 82, 118, 125 };
    static const uint64_t positive[] = { 0, 63, 64, 127, 128, 4096, INT32_MAX, UINT64_C(1) << 55, UINT64_C(1) << 56, INT64_MAX };
    static const int64_t offsets[] = { 0, -8, 8, 504, -512, -1016, 1024, -(INT64_C(1) << 59), INT64_MAX - 7, INT64_MIN };
    uint32_t offset = 0;
    uint32_t depth = 0;
    for (uint32_t i = 0; i < count; i += 1)
    {
        uint32_t kind = ops[shape][(i + placement) % 12];
        if (kind == EMISSION_FRAME_RESTORE_STATE && depth == 0)
        {
            kind = EMISSION_FRAME_REMEMBER_STATE;
        }
        if (kind == EMISSION_FRAME_REMEMBER_STATE && depth == BUSTER_UNWIND_ROW_STATES)
        {
            kind = EMISSION_FRAME_RESTORE_STATE;
        }
        depth += kind == EMISSION_FRAME_REMEMBER_STATE;
        depth -= kind == EMISSION_FRAME_RESTORE_STATE;
        offset += shape < 2 ? (i + placement) % 7 : deltas[(i + placement) % 8];
        const uint32_t reg = registers[(i + placement) % 6];
        EmissionFrameRow row = {
            .offset = offset,
            .kind = (uint8_t)kind,
        };
        switch (kind)
        {
            case EMISSION_FRAME_CFA:
            case EMISSION_FRAME_CFA_OFFSET:
                row.reg = kind == EMISSION_FRAME_CFA ? (uint16_t)(((i + placement) & 1) != 0 ? 6 : 7) : 0;
                row.value = shape != 3 ? 8 * (1 + (int64_t)(i + placement) % 7) : (int64_t)positive[(i + placement) % 10];
                break;
            case EMISSION_FRAME_OFFSET:
                row.reg = shape != 3 ? (uint16_t)reg : registers[(i + placement) % 13];
                row.value = shape != 3 ? -8 * (2 + (int64_t)(i + placement) % 6) : offsets[(i + placement) % 10];
                break;
            case EMISSION_FRAME_REGISTER:
                row.reg = (uint16_t)reg;
                row.value = (i + placement) % 16;
                break;
            case EMISSION_FRAME_RESTORE:
            case EMISSION_FRAME_SAME_VALUE:
            case EMISSION_FRAME_UNDEFINED:
                row.reg = (uint16_t)reg;
                break;
        }
        fixture->rows[i] = row;
    }
    fixture->function = (UnwindFunction){
        .size = offset + 1,
        .open = BUSTER_UNWIND_ROWS,
        .rows = fixture->rows,
        .row_count = count,
    };
    fixture->start = 40 + 8 * (placement % 8);
}

static bool verify(Fixture* fixture)
{
    uint8_t base_bytes[CAPACITY];
    uint8_t head_bytes[CAPACITY];
    memset(base_bytes, 0x5a, sizeof(base_bytes));
    memset(head_bytes, 0x5a, sizeof(head_bytes));
    UnwindWriter base = { .bytes = base_bytes, .size = fixture->start };
    UnwindWriter head = { .bytes = head_bytes, .size = fixture->start };
    UnwindWriter count_base = { .size = fixture->start };
    UnwindWriter count_head = { .size = fixture->start };
    unwind_rows_base(&base, &fixture->function, 0);
    unwind_rows_head(&head, &fixture->function, 0);
    unwind_rows_base(&count_base, &fixture->function, 0);
    unwind_rows_head(&count_head, &fixture->function, 0);
    return base.size == head.size && base.size == count_base.size && base.size == count_head.size && memcmp(base_bytes, head_bytes, sizeof(base_bytes)) == 0;
}

typedef void Encode(UnwindWriter*, const UnwindFunction*, uint64_t);

static uint64_t timestamp(void)
{
    _mm_lfence();
    const uint64_t ticks = __rdtsc();
    _mm_lfence();
    return ticks;
}

static __attribute__((noinline)) uint64_t sample(Encode* encode, bool output, uint32_t iterations)
{
    const uint64_t begin = timestamp();
    uint64_t total = 0;
    for (uint32_t repeat = 0; repeat < iterations; repeat += 1)
    {
        for (uint32_t copy = 0; copy < COPIES; copy += 1)
        {
            Fixture* fixture = &fixtures[copy];
            UnwindWriter writer = { .bytes = output ? fixture->bytes : 0, .size = fixture->start };
            encode(&writer, &fixture->function, 0);
            total += writer.size;
        }
    }
    const uint64_t end = timestamp();
    asm volatile("" : : "r"(total) : "memory");
    return end - begin;
}

static int order(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

int main(void)
{
    static const uint32_t counts[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 111, 112, 113, 127, 128, 129, 159, 160, 161, 191, 192, 193, 223, 224, 225, 255, 256 };
    Encode* const functions[] = { unwind_rows_base, unwind_rows_head, unwind_rows_base };
    bool ok = true;
    puts("block,shape,output,rows,base_ticks,head_ticks,head_over_base,control_ticks,control_over_base");
    for (uint32_t block = 0; ok && block < 3; block += 1)
    {
        for (uint32_t shape = 0; ok && shape < sizeof(ops) / sizeof(ops[0]); shape += 1)
        {
            for (uint32_t row = 0; ok && row < sizeof(counts) / sizeof(counts[0]); row += 1)
            {
                const uint32_t count = counts[row];
                for (uint32_t copy = 0; ok && copy < COPIES; copy += 1)
                {
                    setup(&fixtures[copy], count, copy + 16 * block, shape);
                    ok = verify(&fixtures[copy]);
                }
                if (!ok)
                {
                    fprintf(stderr, "unequal output at block %u, shape %u, count %u\n", block, shape, count);
                }
                for (uint32_t output = 0; ok && output < 2; output += 1)
                {
                    uint64_t ticks[3][REPEATS];
                    const uint32_t iterations = 4096 / (count + 1);
                    for (uint32_t run = 0; run < REPEATS; run += 1)
                    {
                        for (uint32_t lane = 0; lane < 3; lane += 1)
                        {
                            const uint32_t index = (lane + run + block) % 3;
                            ticks[index][run] = sample(functions[index], output != 0, iterations);
                        }
                    }
                    for (uint32_t lane = 0; lane < 3; lane += 1)
                    {
                        qsort(ticks[lane], REPEATS, sizeof(ticks[0][0]), order);
                    }
                    const double scale = (double)(iterations * COPIES);
                    const double base = ticks[0][REPEATS / 2] / scale;
                    const double head = ticks[1][REPEATS / 2] / scale;
                    const double control = ticks[2][REPEATS / 2] / scale;
                    printf("%u,%u,%u,%u,%.3f,%.3f,%.5f,%.3f,%.5f\n", block, shape, output, count, base, head, head / base, control, control / base);
                }
            }
        }
    }
    return ok ? 0 : 1;
}
