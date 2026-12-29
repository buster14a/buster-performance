#define WRAP(x) typeof_unqual(x)
#define WRAP_LONG typeof_unqual long
#if SET == 1
#include "grouped.h"
#else
#include "single.h"
#endif
int main(void)
{
    int seed = 0;
#if SET == 1
    WRAP(seed) value = seed;
#else
    WRAP_LONG value = seed;
#endif
    return sizeof value != sizeof(long);
}
