// Standalone C relation-builtin conformance control for #6742. Compile with
// BUSTER_CASE=1..6 and BUSTER_PRECISION=1..4; exit zero means every check passed.

#if !defined(BUSTER_CASE) || BUSTER_CASE < 1 || BUSTER_CASE > 6
#error "BUSTER_CASE must be 1..6"
#endif
#if !defined(BUSTER_PRECISION) || BUSTER_PRECISION < 1 || BUSTER_PRECISION > 4
#error "BUSTER_PRECISION must be 1..4"
#endif

#if BUSTER_PRECISION == 1
typedef float Real;
#elif BUSTER_PRECISION == 2
typedef double Real;
#elif BUSTER_PRECISION == 3
typedef long double Real;
#else
typedef __float128 Real;
#endif

#if BUSTER_CASE == 1
#define BUSTER_RELATION(a, b) __builtin_isgreater((a), (b))
#elif BUSTER_CASE == 2
#define BUSTER_RELATION(a, b) __builtin_isgreaterequal((a), (b))
#elif BUSTER_CASE == 3
#define BUSTER_RELATION(a, b) __builtin_isless((a), (b))
#elif BUSTER_CASE == 4
#define BUSTER_RELATION(a, b) __builtin_islessequal((a), (b))
#elif BUSTER_CASE == 5
#define BUSTER_RELATION(a, b) __builtin_islessgreater((a), (b))
#else
#define BUSTER_RELATION(a, b) __builtin_isunordered((a), (b))
#endif

#include <fenv.h>

int main(void)
{
    union Representation
    {
        unsigned long long bytes;
        double value;
    };
    const union Representation quiet = { 0x7ff8000000000000ULL };
    volatile Real a = (Real)quiet.value;
    volatile Real b = (Real)7;
    int result = 1;
    if (feclearexcept(FE_ALL_EXCEPT) == 0)
    {
        volatile int ab = BUSTER_RELATION(a, b);
        volatile int ba = BUSTER_RELATION(b, a);
        volatile int aa = BUSTER_RELATION(a, a);
        int invalid = fetestexcept(FE_INVALID);
        int expected = BUSTER_CASE == 6;
        result = 2 * (ab != expected) + 4 * (ba != expected) + 8 * (aa != expected) + 16 * (invalid != 0);
    }
    return result;
}
