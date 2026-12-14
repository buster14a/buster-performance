// #3479: one kernel called in a loop at one trip count, for perf stat at a matched entry residue.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
size_t VARIANT_k_count_eq_u8(const uint8_t* a, size_t n, uint8_t v);
static uint8_t data[4096];
int main(int argc, char** argv)
{
    const size_t n = argc > 1 ? (size_t)atoi(argv[1]) : 1;
    const long reps = argc > 2 ? atol(argv[2]) : 100000000;
    size_t (*volatile f)(const uint8_t*, size_t, uint8_t) = VARIANT_k_count_eq_u8;
    size_t total = 0;
    for (long r = 0; r < reps; r += 1)
    {
        total += f(data, n, 77);
    }
    printf("%zu\n", total);
    return 0;
}
