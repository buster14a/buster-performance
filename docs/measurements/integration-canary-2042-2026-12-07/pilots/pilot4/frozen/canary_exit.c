// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// buster#2042's generated-runtime slowdown, linked last into EVERY side's Lua program so that every side has the same
// layout: at exit the program spins until CANARY_SCALE millionths of the time since its constructor ran have passed.
// The base and candidate objects have CANARY_SCALE 1000000 (no spin); the slowdown's 1030000 (3% longer). The scale is
// a volatile constant, so the two objects differ only in its four bytes of .rodata, not in their code or sizes.
#include <stdint.h>
#include <time.h>

#ifndef CANARY_SCALE
#error "CANARY_SCALE (millionths of the program's own time, 1000000 for none) is required"
#endif

static const volatile uint32_t canary_scale = CANARY_SCALE;
static uint64_t canary_start;

static uint64_t canary_now_ns(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * UINT64_C(1000000000) + (uint64_t)now.tv_nsec;
}

__attribute__((constructor)) static void canary_begin(void)
{
    canary_start = canary_now_ns();
}

__attribute__((destructor)) static void canary_finish(void)
{
    const uint64_t ran = canary_now_ns() - canary_start;
    const uint64_t end = canary_start + ran * canary_scale / UINT64_C(1000000);
    while (canary_now_ns() < end)
    {
    }
}
