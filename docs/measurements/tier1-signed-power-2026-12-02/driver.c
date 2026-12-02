#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { count = 4096 };
static long wide[count];
static int narrow[count];

unsigned long q32(const int*, unsigned);
unsigned long r32(const int*, unsigned);
unsigned long q64(const long*, unsigned);
unsigned long r64(const long*, unsigned);
unsigned long q40(const long*, unsigned);
unsigned long r40(const long*, unsigned);
unsigned long rwide(const long*, unsigned);
unsigned long qmin(const long*, unsigned);
unsigned long rmin(const long*, unsigned);

static unsigned long run(unsigned kernel, unsigned offset, unsigned length)
{
    switch (kernel)
    {
    case 0: return q32(narrow + offset, length);
    case 1: return r32(narrow + offset, length);
    case 2: return q64(wide + offset, length);
    case 3: return r64(wide + offset, length);
    case 4: return q40(wide + offset, length);
    case 5: return r40(wide + offset, length);
    case 6: return rwide(wide + offset, length);
    case 7: return qmin(wide + offset, length);
    case 8: return rmin(wide + offset, length);
    default: abort();
    }
}

int main(int argc, char** argv)
{
    static const long edges[] = { LONG_MIN, LONG_MAX, INT_MIN, INT_MAX, -1, 0, 1, -9, -8, -7, 7, 8, 9 };
    uint64_t random = 0x4f4e3d2c1b0a0908ULL;
    for (unsigned i = 0; i < count; ++i)
    {
        random ^= random << 13;
        random ^= random >> 7;
        random ^= random << 17;
        wide[i] = i < sizeof(edges) / sizeof(*edges) ? edges[i] : (long)random;
        narrow[i] = (int)wide[i];
    }
    if (argc == 1)
    {
        for (unsigned kernel = 0; kernel < 9; ++kernel)
        {
            printf("%016lx\n", run(kernel, 0, 0));
            for (unsigned i = 0; i < count; ++i)
            {
                printf("%016lx\n", run(kernel, i, 1));
            }
            printf("%016lx\n", run(kernel, 0, count));
        }
    }
    else if (argc == 2 && argv[1][0] >= '0' && argv[1][0] <= '8' && argv[1][1] == 0)
    {
        unsigned long sum = 0;
        for (unsigned r = 0; r < 8192; ++r)
        {
            sum += run((unsigned)(argv[1][0] - '0'), 0, count);
        }
        printf("%016lx\n", sum);
    }
    else
    {
        return 2;
    }
    return 0;
}
