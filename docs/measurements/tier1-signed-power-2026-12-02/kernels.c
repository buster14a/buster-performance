#define KERNEL(name, type, expression)                          \
    unsigned long name(const type* values, unsigned count)       \
    {                                                           \
        unsigned long sum = 0;                                  \
        for (unsigned i = 0; i < count; ++i)                    \
        {                                                       \
            type x = values[i];                                 \
            sum += (unsigned long)(expression);                 \
        }                                                       \
        return sum;                                             \
    }

KERNEL(q32, int, x / -8)
KERNEL(r32, int, x % -8)
KERNEL(q64, long, x / -8L)
KERNEL(r64, long, x % -8L)
KERNEL(q40, long, x / -(1L << 40))
KERNEL(r40, long, x % -(1L << 40))
KERNEL(rwide, long, x % -(1L << 32))
KERNEL(qmin, long, x / (-9223372036854775807L - 1))
KERNEL(rmin, long, x % (-9223372036854775807L - 1))
