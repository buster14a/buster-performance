// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare all byte pairs, short boundary neighborhoods and 32/64-bit constants at the narrowing thresholds.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <limits.h>

static volatile uint32_t seen;
#define NOINLINE __attribute__((noinline))
#define CMP(a, b) do { \
    if ((a) <  (b)) { seen = seen * 33u + 1u; } \
    if ((a) <= (b)) { seen = seen * 33u + 2u; } \
    if ((a) >  (b)) { seen = seen * 33u + 4u; } \
    if ((a) >= (b)) { seen = seen * 33u + 8u; } \
    if ((a) == (b)) { seen = seen * 33u + 16u; } \
    if ((a) != (b)) { seen = seen * 33u + 32u; } \
} while (0)
#define LITERALS(x) \
    CMP(x, -32769); CMP(-32768, x); CMP(x, -129); CMP(-128, x); CMP(x, -1); CMP(0u, x); \
    CMP(x, 1); CMP(127, x); CMP(128, x); CMP(x, 254); CMP(x, 255u); CMP(256, x); \
    CMP(x, 32767); CMP(32768, x); CMP(x, 65535); CMP(65536, x); CMP(x, -1u); \
    CMP(x, 0x7fffffffu); CMP(0x80000000u, x); CMP(x, 0xffffffffffffffffull); CMP(0x100000000ll, x)
#define CHECK(T, name) \
NOINLINE uint32_t name(T a, T b, T* left, T* right) \
{ \
    CMP(a, b); CMP(a, *right); CMP(*left, b); CMP(*left, *right); \
    CMP((volatile T)*left, a); LITERALS(a); LITERALS(*right); \
    return seen ^ (uint32_t)(a < b) ^ (uint32_t)(*left > *right) ^ (*right == 254); \
}
CHECK(uint8_t, u8)
CHECK(int8_t, i8)
CHECK(int16_t, i16)
CHECK(uint16_t, u16)

NOINLINE uint32_t mix(uint8_t x, int8_t a, int16_t b, uint16_t y)
{
    CMP(a, x);
    CMP(b, y);
    CMP(x, b);
    CMP(a, y);
    CMP((unsigned)b, (unsigned)a);
    CMP((uint64_t)y, (int64_t)a);
    return seen;
}

NOINLINE uint32_t alias(uint8_t* d, uint8_t* s, uint8_t other)
{
    uint8_t a = *s;
    *d = other;
    if (a == other)
    {
        seen += 3;
    }
    volatile uint8_t* p = d;
    if (*p++ < other)
    {
        seen += 17;
    }
    if (*s++ == other)
    {
        seen += 41;
    }
    return seen + *p + *s;
}

int main(void)
{
    uint32_t v = 13;
    for (unsigned x = 0; x < 256; ++x)
    {
        for (unsigned y = 0; y < 256; ++y)
        {
            uint8_t a[2] = {(uint8_t)x, (uint8_t)y};
            int8_t b[2] = {(int8_t)((int)x - 128), (int8_t)((int)y - 128)};
            uint16_t u[2] = {(uint16_t)(x * 256 + y), (uint16_t)(y * 256 + x)};
            int16_t t[2] = {(int16_t)((int)u[0] - 32768), (int16_t)((int)u[1] - 32768)};
            v = v * 97u + u8(a[0], a[1], &a[0], &a[1]);
            v = v * 97u + i8(b[0], b[1], &b[0], &b[1]);
            v = v * 97u + u16(u[0], u[1], &u[0], &u[1]);
            v = v * 97u + i16(t[0], t[1], &t[0], &t[1]);
            v = v * 97u + mix(a[0], b[1], t[0], u[1]);
            v = v * 97u + alias(a, a, (uint8_t)y);
        }
        printf("%u %u\n", v, seen);
    }
    return 0;
}
