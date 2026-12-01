// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compile a separate copy with -DREFERENCE for the Clang correctness oracle.
#ifdef REFERENCE
#define KERNEL(name) reference_##name
#else
#define KERNEL(name) name
#endif

#define ARRAY_LOOP(name, type, expression) \
    void KERNEL(name)(void* output, const void* input, unsigned long count) \
    { \
        type* destination = output; \
        const type* source = input; \
        for (unsigned long i = 0; i < count; i += 1) \
        { \
            destination[i] = source[i] expression; \
        } \
    }

ARRAY_LOOP(udiv32, unsigned int, / 16u)
ARRAY_LOOP(sdiv32, int, / 16)
ARRAY_LOOP(srem32, int, % 16)
ARRAY_LOOP(urem32, unsigned int, % 64u)
ARRAY_LOOP(sdiv64, long, / -8L)
ARRAY_LOOP(urem64, unsigned long, % (1UL << 40))
ARRAY_LOOP(udiv7_control, unsigned int, / 7u)
ARRAY_LOOP(shift_left32, unsigned int, << 5)

// The front end sees a local denominator. SSA promotion exposes its value to Tier 1.
void KERNEL(local_sdiv32)(void* output, const void* input, unsigned long count)
{
    int* destination = output;
    const int* source = input;
    int divisor = 16;
    for (unsigned long i = 0; i < count; i += 1)
    {
        destination[i] = source[i] / divisor;
    }
}

void KERNEL(local_urem64)(void* output, const void* input, unsigned long count)
{
    unsigned long* destination = output;
    const unsigned long* source = input;
    unsigned long divisor = 1UL << 40;
    for (unsigned long i = 0; i < count; i += 1)
    {
        destination[i] = source[i] % divisor;
    }
}
