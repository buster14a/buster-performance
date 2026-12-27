// Integer folds with sparse, dense and empty masks. Build the serial functions
// with clang -DREF and the original names with buster-opt.
#include <stdint.h>

#ifdef REF
#define _Gang(...)
#define _Foreach for
#define FN(x) serial_##x
#else
#define FN(x) x
#endif

#define STRESS(name, T, A, N) \
void FN(name)(T* out, const T* in, const int* pred, int n) \
{ \
    T product = (T)0xe7784903u; \
    T sum = (T)0xbad2u; \
    T last = (T)0x45u; \
    T band = (T)(~(A)0); \
    T bor = (T)0; \
    T bxor = (T)0x2a; \
    _Foreach (int i = 1; i <= n; ++i) _Gang(N) \
    { \
        const T item = in[i]; \
        if (pred[i] < 0) \
        { \
            continue; \
        } \
        product *= (A)(item | 1); \
        if (item & 2) \
        { \
            sum += item; \
            band &= item; \
        } \
        else \
        { \
            sum -= item; \
        } \
        if (pred[i] & 1) \
        { \
            last = item; \
        } \
        if (pred[i] & 4) \
        { \
            last = (T)(item ^ 0x7d); \
        } \
        if ((item & 3) == 1) \
        { \
            bxor ^= item; \
        } \
        else \
        { \
            bor |= item; \
        } \
    } \
    out[0] = product; \
    out[1] = sum; \
    out[2] = last; \
    out[3] = band; \
    out[4] = bor; \
    out[5] = bxor; \
}

#define SIZES(N) \
    STRESS(u8_##N, uint8_t, uint32_t, N) \
    STRESS(u16_##N, uint16_t, uint32_t, N) \
    STRESS(u32_##N, uint32_t, uint32_t, N) \
    STRESS(u64_##N, uint64_t, uint64_t, N)
SIZES(4)
SIZES(8)
SIZES(16)
SIZES(32)
SIZES(64)

void FN(step)(unsigned* a, int start, int end, int n)
{
    int i;
    _Foreach (i = start; i < end; i += 3) _Gang(32)
    {
        a[i] += n;
    }
    a[511] = i;
    _Foreach (i = end; i >= start; i -= 5) _Gang(64)
    {
        a[i] ^= 0x73917bb5u;
    }
    a[510] = i;
}

void FN(eq)(int* a, unsigned start, unsigned end)
{
    unsigned i;
    _Foreach (i = start; i <= end; ++i) _Gang(8)
    {
        a[i] = (int)i;
    }
    a[511] = i;
    _Foreach (i = end; i > start; i--) _Gang(16)
    {
        a[i] -= 50;
    }
    a[510] = i;
}
