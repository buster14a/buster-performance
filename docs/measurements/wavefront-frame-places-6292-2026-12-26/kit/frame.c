// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exercise both places of small copies, their neighbours, an aggregate on the
// outgoing stack, and a fill byte which shares bits with copy counts.
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static unsigned long long result = 5u;

__attribute__((noinline)) static void check(const unsigned char* p, size_t n)
{
    for (size_t i = 0u; i < n; i += 1u)
    {
        result = result * 1000003u + p[i];
    }
}

#define EXERCISE(N) \
    typedef struct { unsigned char bytes[N]; } Value##N; \
    __attribute__((noinline)) static Value##N take##N(int a, int b, int c, int d, int e, int f, int g, Value##N v) \
    { \
        check(v.bytes, sizeof(v.bytes)); \
        v.bytes[N - 1] ^= (unsigned char)(a + b + c + d + e + f + g); \
        return v; \
    } \
    __attribute__((noinline)) static void run##N(const unsigned char* src, unsigned char* dst, unsigned seed) \
    { \
        struct { unsigned char header[7]; Value##N x; unsigned char gap[13]; Value##N y; unsigned char tail[9]; } local; \
        memset(&local, 0x52, sizeof(local)); \
        memcpy(local.x.bytes, src, N); \
        check((const unsigned char*)&local, sizeof(local)); \
        local.y = local.x; \
        local.y = take##N(1, 2, 3, 4, 5, 6, (int)seed, local.y); \
        check((const unsigned char*)&local, sizeof(local)); \
        memcpy(dst, local.y.bytes, N); \
        check(dst - 1, N + 2); \
        memset(local.x.bytes, 0, N); \
        memset(local.y.bytes, 255, N); \
        check((const unsigned char*)&local, sizeof(local)); \
        memset(local.x.bytes, 1, N); \
        check((const unsigned char*)&local, sizeof(local)); \
        memset(local.x.bytes, 64, N); \
        memset(local.y.bytes, 128, N); \
        check((const unsigned char*)&local, sizeof(local)); \
        memset(local.x.bytes, 192, N); \
        memset(local.y.bytes, 255 - N, N); \
        check((const unsigned char*)&local, sizeof(local)); \
        memcpy(local.x.bytes, local.y.bytes, N); \
        check((const unsigned char*)&local, sizeof(local)); \
    }

#define EACH(M) \
    M(1) M(2) M(3) M(4) M(5) M(6) M(7) M(8) \
    M(9) M(10) M(11) M(12) M(13) M(14) M(15) M(16) \
    M(17) M(18) M(19) M(20) M(21) M(22) M(23) M(24) \
    M(25) M(26) M(27) M(28) M(29) M(30) M(31) M(32) \
    M(33) M(34) M(35) M(36) M(37) M(38) M(39) M(40) \
    M(41) M(42) M(43) M(44) M(45) M(46) M(47) M(48) \
    M(49) M(50) M(51) M(52) M(53) M(54) M(55) M(56) \
    M(57) M(58) M(59) M(60) M(61) M(62) M(63) M(64) \
    M(65) M(79) M(128)

EACH(EXERCISE)

int main(void)
{
    unsigned char src[256];
    unsigned char dst[256];
    for (unsigned t = 0u; t < 128u; t += 1u)
    {
        for (size_t i = 0u; i < sizeof(src); i += 1u)
        {
            src[i] = (unsigned char)(i * 197u + t * 11u);
            dst[i] = (unsigned char)(95u ^ t);
        }
#define RUN(N) run##N(src + (t & 63), dst + 1 + ((3 * t) & 63), t);
        EACH(RUN)
        check(dst, sizeof(dst));
        printf("%u %llu\n", t, result);
    }
    return 0;
}
