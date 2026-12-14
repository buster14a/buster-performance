// maskload.c: what do 8 loads of 64 bytes from cold consecutive rows cost on this machine, plain, under a full mask
// held in a register, and under an empty mask? Rows are 64 bytes at an 8-aligned place, as an ELF section table's are.
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static uint64_t now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

static uint64_t next(uint64_t* state)
{
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return *state;
}

__attribute__((noinline)) static uint64_t run(const char* buffer, uint64_t bytes, uint32_t rounds, int mode, uint32_t real, uint64_t seed)
{
    uint64_t state = 0x9e3779b97f4a7c15ull + seed;
    __m512i sum = _mm512_setzero_si512();
    for (uint32_t i = 0; i < rounds; i += 1)
    {
        const uint64_t place = (next(&state) % ((bytes - 1024) / 8)) * 8;
        const char* table = buffer + place;
        for (uint32_t r = 0; r < 8; r += 1)
        {
            __mmask8 mask = r < real ? 0xff : 0;
            __asm__("" : "+k"(mask));
            __m512i row;
            if (mode == 0)
            {
                row = r < real ? _mm512_loadu_si512(table + r * 64) : _mm512_setzero_si512();
            }
            else if (mode == 1)
            {
                row = _mm512_maskz_loadu_epi64(mask, table + r * 64);
            }
            else
            {
                // The masked rows read the first row again.
                row = _mm512_maskz_loadu_epi64(mask, table + (r < real ? r : 0) * 64);
            }
            sum = _mm512_add_epi64(sum, row);
        }
    }
    return (uint64_t)_mm512_reduce_add_epi64(sum);
}

int main(int argc, char** argv)
{
    const uint64_t megabytes = argc > 1 ? strtoull(argv[1], 0, 10) : 1024;
    const uint64_t bytes = megabytes << 20;
    char* buffer = aligned_alloc(4096, bytes);
    memset(buffer, 1, bytes);
    const uint32_t rounds = 2000000;
    static const char* names[] = { "plain, zeros for the rest", "masked, empty masks past the rows", "masked, the rest reads row 0" };
    for (uint32_t real = 1; real <= 8; real += real < 4 ? 1 : 2)
    {
        for (int mode = 0; mode < 3; mode += 1)
        {
            uint64_t best = ~0ull;
            uint64_t sum = 0;
            for (uint32_t t = 0; t < 5; t += 1)
            {
                const uint64_t start = now();
                sum += run(buffer + 8, bytes - 8, rounds, mode, real, start);
                const uint64_t elapsed = now() - start;
                best = elapsed < best ? elapsed : best;
            }
            printf("%4llu MB rows %u %-36s %6.1f ns a batch\n", (unsigned long long)megabytes, real, names[mode], (double)best / rounds);
            if (sum == 1) { printf("!\n"); }
        }
    }
    return 0;
}
