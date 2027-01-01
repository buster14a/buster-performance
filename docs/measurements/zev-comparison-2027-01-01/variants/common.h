#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
/* R: loops with the test at the bottom */
#if R
#define LOOP(c, ...) if (c) { do { __VA_ARGS__ } while (c); }
#else
#define LOOP(c, ...) while (c) { __VA_ARGS__ }
#endif
/* D: division by constants as multiply and shift (Hacker's Delight, signed 64 bits) */
#if D
/* operands here are in [0, 2^31), so one 64-bit product is exact; the sign term stays, as the general form needs it */
#define REM997(x) ((x) - ((((x) * 2205640177LL) >> 41) + (int64_t)((uint64_t)(x) >> 63)) * 997)
#define REM15000(x) ((x) - ((((x) * 2345624806LL) >> 45) + (int64_t)((uint64_t)(x) >> 63)) * 15000)
#define REM10000(x) ((x) - ((((x) * 3518437209LL) >> 45) + (int64_t)((uint64_t)(x) >> 63)) * 10000)
#define HALF(x) (((x) + (int64_t)((uint64_t)(x) >> 63)) >> 1)
#define EVEN(x) (((x) & 1) == 0)
#else
#define REM997(x) ((x) % 997)
#define REM15000(x) ((x) % 15000)
#define REM10000(x) ((x) % 10000)
#define HALF(x) ((x) / 2)
#define EVEN(x) ((x) % 2 == 0)
#endif
typedef int64_t v4 __attribute__((vector_size(32), aligned(8), may_alias));
