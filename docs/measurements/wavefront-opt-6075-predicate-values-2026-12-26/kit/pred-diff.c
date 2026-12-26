// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static volatile unsigned trace;
static volatile double argument;

static __attribute__((noinline)) unsigned tick(unsigned x)
{
    trace = 37 * trace + 1;
    return x * 17u + trace;
}

#define TEST(OP, N) do { \
    int f = a OP b; \
    h = (h * 41u) ^ (unsigned)!(a OP b); \
    h = (h * 41u) ^ (unsigned)((a OP b) == 1); \
    h = (h * 41u) ^ (unsigned)((a OP b) != 0); \
    h = (h * 41u) ^ (unsigned)((a OP b) != 1); \
    h = (h * 41u) ^ (unsigned)((a OP b) == 0); \
    if (f) h += tick(N); \
    if (!(a OP b)) h -= tick(h); \
    if (!f) h *= 11u; \
    h ^= ((a OP b) != -1) + 2u*((a OP b) == 2); \
    h += !!(a OP b) + !(a OP b) * 31 + (f << 19); \
} while (0)
#define CASE(FN, T) static __attribute__((noinline)) unsigned FN(T a, T b) \
{ \
    unsigned h = 0u; \
    TEST(==, 1); TEST(!=, 2); TEST(<, 3); TEST(<=, 4); TEST(>, 5); TEST(>=, 6); \
    return h; \
}
CASE(real, double)
CASE(single, float)
CASE(integer, int)
CASE(positive, unsigned)

static __attribute__((noinline)) unsigned stored(unsigned x, unsigned y)
{
    int b = x > y;
    const unsigned f = b;
    int c = !(x < y);
    x = tick(y);
    if ((x & 1u) != 0u)
    {
        y = tick(x);
    }
    unsigned h = x + y;
    if (b)
    {
        h *= 11;
    }
    if (!c)
    {
        h -= 7;
    }
    h ^= (unsigned)(x == y) + 32u*f + 67u*(unsigned)!b + 100u*(unsigned)c;
    return h;
}

static __attribute__((noinline)) unsigned from_volatile(double a)
{
    const int first = argument <= a;
    argument = a;
    const int second = argument > a;
    return !first * 100 + first * 9 + second * 3 + !second;
}

int main(void)
{
    static const uint64_t bits[] = {
        UINT64_C(0), UINT64_C(0x8000000000000000), UINT64_C(1), UINT64_C(0x8000000000000001),
        UINT64_C(0x3ff0000000000000), UINT64_C(0xbff0000000000000), UINT64_C(0x4000000000000000),
        UINT64_C(0x7ff0000000000000), UINT64_C(0xfff0000000000000),
        UINT64_C(0x7ff8000000000001), UINT64_C(0xfff8888888888888)
    };
    static const int ints[] = { INT_MIN, INT_MIN + 1, -3, -1, 0, 1, 2, 3, 5, 6, 8, 255, 256, INT_MAX - 1, INT_MAX };
    for (unsigned i = 0; i < sizeof(bits) / sizeof(bits[0]); ++i)
    {
        for (unsigned j = 0; j < sizeof(bits) / sizeof(bits[0]); ++j)
        {
            double a;
            double b;
            memcpy(&a, &bits[i], sizeof a);
            memcpy(&b, &bits[j], sizeof b);
            argument = b;
            const unsigned d = real(a, b);
            const unsigned f = single((float)a, (float)b);
            const unsigned v = from_volatile(a);
            printf("%u %u %u %u\n", d, f, v, trace);
        }
    }
    for (unsigned i = 0; i < sizeof(ints) / sizeof(ints[0]); ++i)
    {
        for (unsigned j = 0; j < sizeof(ints) / sizeof(ints[0]); ++j)
        {
            const unsigned s = integer(ints[i], ints[j]);
            const unsigned u = positive((unsigned)ints[i], (unsigned)ints[j]);
            const unsigned t = stored((unsigned)ints[i], (unsigned)ints[j]);
            printf("%u %u %u %u\n", s, u, t, trace);
        }
    }
    return 0;
}
