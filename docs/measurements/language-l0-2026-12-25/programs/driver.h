// Harness for one module. The C printer emits only declarations,
// import models and thin adapters in this translation unit.
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inputs.h"

static int boundary;
static int complete_only;
static int selected(const char* function, unsigned seed)
{
    unsigned status = 0;
    if (complete_only)
    {
        char name[64];
        unsigned index;
        if (scanf("%63s%u%u%*s%*s", name, &index, &status) != 3 || strcmp(name, function) || index != seed)
        {
            abort();
        }
    }
    return status == 0;
}

static jmp_buf env;
static unsigned char data[1 << 20] __attribute__((aligned(64)));
static u64 raw;
static u32 remaining;
static u32 fault;

void l0_fail(u32 at)
{
    fault = at;
    longjmp(env, 1);
}
void l0_tick(void)
{
    if (!remaining--)
    {
        l0_fail(~0u);
    }
}
static u64 bits(unsigned seed, unsigned index)
{
    u64 v = seed * 2654435761ull + index;
    v = (v ^ (v >> 13)) * 0xd6e8feb86659fd93ull;
    v ^= v >> 32;
    return seed <= 1 ? seed : seed < 6 ? v % 8 : v;
}
static void* memory(unsigned start, unsigned count, unsigned size, unsigned stride, unsigned seed)
{
    if (!stride)
    {
        stride = size % 2 ? 1 : size % 4 ? 2 : 4;
    }
    if (start + count * size > sizeof(data))
    {
        abort();
    }
    for (unsigned i = start; i < start + count * size; i += stride)
    {
        u64 v = bits(seed, 16 + i / stride);
        memcpy(data + i, &v, stride);
    }
    return data + start;
}
static void report(const char* function, unsigned seed, unsigned end)
{
    u64 hash = 0;
    if (!fault)
    {
        for (unsigned j = 0; j < end; ++j)
        {
            hash = hash * 131 + data[j];
        }
    }
    printf("%s %u %u %016llx %016llx\n", function, seed, fault, raw, hash);
}
