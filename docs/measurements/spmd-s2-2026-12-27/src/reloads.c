// Test both arms when an intervening store can alias either input.
// Compare every byte, including stores through the alias and inactive lanes.
#include <stdint.h>
#ifdef REF
#include <stdio.h>
#include <string.h>
#define _Foreach for
#define _Gang(...)
#define NAME(x) serial_##x
#else
#define NAME(x) x
#endif
#define SHAPES(M) \
    M(int8_t, c8) M(uint8_t, u8) M(int16_t, c16) M(uint16_t, u16) \
    M(int32_t, c32) M(uint32_t, u32) M(int64_t, c64) M(uint64_t, u64)
#define CLAMP(T,F) \
void NAME(F)(T* lo, T* hi, T* through, const T* x, const T* y, unsigned n, T z) \
{ \
    _Foreach (unsigned i = 0; i < n; ++i) _Gang(WIDTH) \
    { \
        const T a = x[i], b = y[i]; \
        through[i] = z; \
        lo[i] = a < b ? x[i] : y[i]; \
        if ((i & 3u) == 1u) through[i] = (T)(z ^ 63); \
        if (a == b) continue; \
        hi[i] = a >= b ? x[i] : y[i]; \
    } \
}
SHAPES(CLAMP)
#ifdef REF
static uint64_t state = 83749937987ull;
static uint64_t rnd(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}
enum { LEN = 196 };
static int calls;
#define TEST(T,F) \
void F(T*,T*,T*,const T*,const T*,unsigned,T); \
static int test_##F(void) \
{ \
    T want[5][LEN], got[5][LEN]; \
    for (unsigned n = 0; n < LEN; n++) \
    { \
        for (int alias = 0; alias < 3; alias++) \
        { \
            for (unsigned k = 0; k < 5; k++) \
                for (unsigned j = 0; j < LEN; j++) want[k][j] = (T)rnd(); \
            for (unsigned j = 0; j < n; j += 7) want[0][j] = want[1][j]; \
            memcpy(got, want, sizeof(got)); \
            const T value = (T)rnd(); \
            serial_##F(want[3], want[4], want[alias], want[0], want[1], n, value); \
            F(got[3], got[4], got[alias], got[0], got[1], n, value); \
            if (memcmp(want, got, sizeof(got))) \
            { \
                for (int k = 0; k < 5; k++) for (unsigned j = 0; j < LEN; j++) if (want[k][j] != got[k][j]) \
                { \
                    printf(#F " n=%u alias=%d array=%d at=%u got=%llx want=%llx\n", n, alias, k, j, (unsigned long long)got[k][j], (unsigned long long)want[k][j]); \
                    return 1; \
                } \
            } \
            ++calls; \
        } \
    } \
    return 0; \
}
SHAPES(TEST)
#define RUN(T,F) bad |= test_##F();
int main(void)
{
    int bad = 0;
    SHAPES(RUN)
    printf("%d full-buffer comparisons, %s\n", calls, bad ? "FAIL" : "PASS");
    return bad;
}
#endif
