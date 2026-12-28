// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Repeated fetches and a table of addresses, in one function and its own translation unit.
// The harness supplies exactly eight instructions in 0..3 and then a stop.
#ifdef BUSTER_THREAD_TEST
#include <stdio.h>
extern unsigned run(unsigned x, const unsigned char* input);

int main(void)
{
    unsigned checked = 0u;
    int failed = 0;
    for (unsigned word = 0u; word < 65536u && !failed; word += 1u)
    {
        unsigned char program[9];
        unsigned seed = word * 0x9e3779b9u;
        unsigned x = seed;
        for (unsigned i = 0u; i < 8u; i += 1u)
        {
            program[i] = (unsigned char)((word >> (2u * i)) & 3u);
            switch (program[i])
            {
                case 0u: x += 7u; break;
                case 1u: x *= 3u; break;
                case 2u: x ^= 0x77u; break;
                default: x -= 9u; break;
            }
        }
        program[8] = 4u;
        failed = run(seed, program) != x;
        checked += !failed;
    }
    printf("%u of 65536 match the switch\n", checked);
    return failed;
}
#else
unsigned run(unsigned x, const unsigned char* input)
{
    static const void* const dispatch[] = { &&add, &&mul, &&flip, &&sub, &&stop };
    goto *dispatch[*input++];
add:
    x += 7u;
    goto *dispatch[*input++];
mul:
    x *= 3u;
    goto *dispatch[*input++];
flip:
    x ^= 0x77u;
    goto *dispatch[*input++];
sub:
    x -= 9u;
    goto *dispatch[*input++];
stop:
    return x;
}
#endif
