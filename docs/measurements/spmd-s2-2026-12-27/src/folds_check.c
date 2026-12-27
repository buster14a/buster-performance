// Run the serial, UBSan-checked oracle before each S2 kernel.
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define ONE(name, T) \
    do \
    { \
        void name(T*, const T*, const int*, int); \
        void serial_##name(T*, const T*, const int*, int); \
        T got[6], ref[6]; \
        serial_##name(ref, items_##T, flags, n); \
        name(got, items_##T, flags, n); \
        if (memcmp(got, ref, sizeof(got)) != 0) \
        { \
            fprintf(stderr, #name " n=%d it=%d\n", n, it); \
            bad = 1; \
        } \
    } while (0)
#define ALL(N) \
    ONE(u8_##N, uint8_t); \
    ONE(u16_##N, uint16_t); \
    ONE(u32_##N, uint32_t); \
    ONE(u64_##N, uint64_t)

void step(unsigned*, int, int, int), serial_step(unsigned*, int, int, int);
void eq(int*, unsigned, unsigned), serial_eq(int*, unsigned, unsigned);

int main(void)
{
    uint8_t items_uint8_t[512];
    uint16_t items_uint16_t[512];
    uint32_t items_uint32_t[512];
    uint64_t items_uint64_t[512];
    int flags[512];
    int bad = 0;
    srand(1u);
    for (int it = 0; it < 3000 && !bad; ++it)
    {
        const int n = it % 487;
        for (int i = 0; i < 512; ++i)
        {
            const uint64_t v = ((uint64_t)rand() << 33) ^ (unsigned)rand();
            items_uint8_t[i] = (uint8_t)v;
            items_uint16_t[i] = (uint16_t)v;
            items_uint32_t[i] = (uint32_t)v;
            items_uint64_t[i] = v;
            flags[i] = it % 31 == 1 ? -1 : it % 23 == 1 ? 3 : (rand() & 63) - 21;
        }
        ALL(4);
        ALL(8);
        ALL(16);
        ALL(32);
        ALL(64);
        unsigned a[512] = { 0 }, b[512] = { 0 };
        int c[512] = { 0 }, d[512] = { 0 };
        const unsigned start = rand() % 111;
        const unsigned end = (unsigned)n;
        serial_step(b, start, end, it);
        step(a, start, end, it);
        serial_eq(d, start, end);
        eq(c, start, end);
        if (memcmp(a, b, sizeof(a)) != 0 || memcmp(c, d, sizeof(c)) != 0)
        {
            fprintf(stderr, "stepped loops n=%d it=%d\n", n, it);
            bad = 1;
        }
    }
    if (!bad)
    {
        puts("66000 integer and index checks, 0 failures");
    }
    return bad;
}
