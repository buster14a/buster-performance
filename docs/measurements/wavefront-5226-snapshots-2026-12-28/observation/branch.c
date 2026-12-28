// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Basic-block witness for the nonblocking refresh-path review on #6564.
// Compile without instrumentation. Link to the instrumented cc.c unit.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { CAP = 1u<<19 };
static uint32_t length;
static uintptr_t address[CAP];
static uint64_t visits[CAP];

static void dump(void)
{
    FILE* f = fopen(getenv("BRANCH_TRACE"),"w");
    assert(f);
    for (unsigned i = 1; i <= length; ++i)
        if (visits[i]) fprintf(f,"0x%lx %lu\n",(unsigned long)address[i],(unsigned long)visits[i]);
    assert(!fclose(f));
}

void __sanitizer_cov_trace_pc_guard_init(uint32_t* current, uint32_t* end)
{
    if (current == end || *current) return;
    if (!length) assert(!atexit(dump));
    for (; current < end; ++current)
    {
        assert(length+1 < CAP);
        *current = ++length;
    }
}

void __sanitizer_cov_trace_pc_guard(uint32_t* p)
{
    if (!*p) return;
    // The byte before the return address belongs to the instrumentation call.
    uintptr_t pc = (uintptr_t)__builtin_return_address(0)-1;
    address[*p] = pc;
    visits[*p]++;
}
