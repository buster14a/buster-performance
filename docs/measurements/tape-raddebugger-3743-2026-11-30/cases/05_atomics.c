typedef unsigned long long U64; typedef unsigned U32; typedef unsigned char U8;
long run(long x)
{
    U64 a = (U64)x; U32 b = 0xf0; U8 c = 3;
    unsigned __int128 big = 5, k = 5, n = ((unsigned __int128)7 << 64) | (U64)x;
    U64 r1 = __atomic_add_fetch(&a, 5, 5), r2 = __atomic_sub_fetch(&a, 2, 5), r3 = __atomic_exchange_n(&a, 100, 5);
    U64 r1b = __atomic_fetch_add(&a, 1, 5), r2b = __atomic_fetch_sub(&a, 1, 5);
    U32 r4 = __atomic_fetch_or(&b, 0x0f, 5), r5 = __atomic_and_fetch(&b, 0x3c, 5), r6 = __atomic_fetch_xor(&b, 0xff, 5);
    U32 r6b = __atomic_or_fetch(&b, 1, 5), r6c = __atomic_xor_fetch(&b, 3, 5), r6d = __atomic_fetch_and(&b, 0x7f, 5);
    U8 r7 = __atomic_fetch_or(&c, 0x80, 5), r8 = __atomic_exchange_n(&c, 7, 5);
    U64 expect = 100;
    int ok1 = __atomic_compare_exchange_n(&a, &expect, 200, 0, 5, 5), ok2 = __atomic_compare_exchange_n(&a, &expect, 300, 0, 5, 5);
    int ok3 = __atomic_compare_exchange_n(&big, &k, n, 0, 5, 5);
    U64 rot = __builtin_rotateleft32(0x80000001u, 4) + __builtin_rotateright64(0x1234ull, 8) + __builtin_rotateleft32(0xf0000000u, (int)x & 31) + __builtin_rotateright32((U32)x, 3) + __builtin_rotateleft64((U64)x, 60);
    __builtin_prefetch(&a);
    __builtin_assume(x > 0);
    return (long)(r1 + r2 * 3 + r3 * 5 + r1b + r2b + r4 + r5 * 7 + r6 * 11 + r6b + r6c * 13 + r6d + r7 * 17 + r8 + c + ok1 * 19 + ok2 * 23 + expect + ok3 * 29 + (U64)(big >> 64) + (U64)big + rot) + __builtin_popcount((unsigned)x) + __builtin_popcountll((U64)x * 0x101) + __builtin_popcountl((unsigned long)a);
}
