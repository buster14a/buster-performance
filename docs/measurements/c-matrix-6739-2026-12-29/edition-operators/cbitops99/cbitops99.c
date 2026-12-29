// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* Standalone C99 bitwise/shift conformance controls for #6739 on x86-64 LP64. */

#if BUSTER_CASE == 1
int main(void)
{
    unsigned int x = 0x12345678u;
    int ok = (x << 0) == x && (x >> 0) == x && ~0u == 0xffffffffu;
    ok = ok && (x & 0x00ff00ffu) == 0x00340078u;
    ok = ok && (x | 0x80000001u) == 0x92345679u;
    ok = ok && (x ^ 0xffffffffu) == 0xedcba987u;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    unsigned short us = 0xffffu;
    unsigned char uc = 0xf0u;
    signed char sc = -1;
    char c = 100;
    int ok = us + 1 == 65536 && (us & 0x00ffu) == 0x00ffu;
    ok = ok && (uc >> 4) == 0x0fu && (uc | 0x0fu) == 0xff && c + 28 == 128;
    return ok && -1 < us && (unsigned int)sc == 0xffffffffu ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int i = -1;
    unsigned int u = 1u;
    int ok = (unsigned int)i == 0xffffffffu && (i & 0xffu) == 0xffu;
    ok = ok && i > u && (i + 1u) == 0u && (i == u) == 0;
    ok = ok && ((unsigned int)-1 >> 31) == 1u;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    unsigned long long h = 1ULL << 63;
    int ok = h == 0x8000000000000000ULL && (h >> 63) == 1ULL;
    ok = ok && (h >> 1) == 0x4000000000000000ULL && (h >> 32) == 0x80000000ULL;
    ok = ok && ((h - 1ULL) >> 1) == 0x3fffffffffffffffULL;
    ok = ok && (h & 0xff00000000000000ULL) == h;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    unsigned long u = 0x8000000000000000UL;
    unsigned int n = 0x80000000u;
    int ok = sizeof(unsigned long) == 8 && sizeof(unsigned int) == 4;
    ok = ok && (u >> 63) == 1UL && (u >> 32) == 0x80000000UL;
    ok = ok && (unsigned long)n == 0x0000000080000000UL;
    ok = ok && (n << 1) == 0u && ((unsigned long)n << 1) == 0x100000000UL;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    long l = -1L;
    unsigned int u = 0x80000000u;
    int ok = sizeof(long) == 8 && sizeof(int) == 4;
    ok = ok && l < u && u + l == 0x7fffffffL && (long)u == 0x80000000L;
    ok = ok && (l + 1L) == 0L && u - 1u == 0x7fffffffu;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    long long s = -1LL;
    unsigned long u = 1UL;
    int ok = s > u && (s + u) == 0UL;
    long long big = 0x4000000000000000LL;
    ok = ok && (unsigned long long)s == 0xffffffffffffffffULL;
    ok = ok && (unsigned long long)big == 0x4000000000000000ULL;
    return ok && sizeof(long) == 8 && sizeof(long long) == 8 ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    long long s = 1LL << 62;
    int ok = s == 0x4000000000000000LL && (s >> 62) == 1LL;
    ok = ok && (s >> 61) == 2LL && (s >> 1) == 0x2000000000000000LL;
    long long t = 1LL << 30;
    ok = ok && (t << 2) == 0x100000000LL && (((t << 2) >> 32) == 1LL);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    unsigned char uc = 0xa5u;
    unsigned short us = 0x8001u;
    unsigned long long ull = 0x8000000000000001ULL;
    long long s = 0x123456789abcdefLL;
    int ok = (uc << 0) == 0xa5 && (uc >> 0) == 0xa5 && (us << 0) == 0x8001 && (us >> 0) == 0x8001;
    ok = ok && (ull << 0) == ull && (ull >> 0) == ull && (s << 0) == s && (s >> 0) == s;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    unsigned long long x = 0x0123456789abcdefULL;
    unsigned int lo = (unsigned int)(x & 0xffffffffULL);
    unsigned int hi = (unsigned int)((x >> 32) & 0xffffffffULL);
    int ok = lo == 0x89abcdefu && hi == 0x01234567u;
    ok = ok && (unsigned char)(x >> 8) == 0xcd && (unsigned short)(x >> 16) == 0x89ab;
    ok = ok && (x & 0x0000ffff0000ffffULL) == 0x000045670000cdefULL;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    unsigned int a[2] = { 0x12345678u };
    int hits = 0, ok;
    a[hits++] |= 0x00ff00ffu;
    ok = hits == 1 && a[0] == 0x12ff56ffu && a[1] == 0u;
    hits = 0;
    a[hits++] &= 0xff00ff00u;
    return ok && hits == 1 && a[0] == 0x12005600u ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    unsigned long long a[2] = { 0x0100000000000001ULL };
    int hits = 0, ok;
    a[hits++] <<= 7;
    ok = hits == 1 && a[0] == 0x8000000000000080ULL && a[1] == 0ULL;
    hits = 0;
    a[hits++] >>= 63;
    return ok && hits == 1 && a[0] == 1ULL && a[1] == 0ULL ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    unsigned int x = 0x0f0f0f0fu;
    unsigned long long y = 0xffffffffffffffffULL;
    x ^= 0x00ff00ffu;
    y ^= 0x8000000000000000ULL;
    unsigned int z = x & 0xff00ff00u;
    return x == 0x0ff00ff0u && y == 0x7fffffffffffffffULL && z == 0x0f000f00u ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    unsigned int x = 0x12345678u;
    unsigned char c = (unsigned char)x;
    unsigned short s = (unsigned short)0x12345u;
    int ok = c == 0x78u && s == 0x2345u;
    x = 0xffffffffu;
    x += 2u;
    return ok && x == 1u && (unsigned char)(x - 2u) == 0xffu ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    signed char sc = -1;
    short sh = -2;
    long long sll = -1LL;
    int ok = (unsigned long long)sll == 0xffffffffffffffffULL;
    ok = ok && (unsigned int)sh == 0xfffffffeu && (unsigned long long)sh == 0xfffffffffffffffeULL;
    ok = ok && (unsigned int)sc == 0xffffffffu && (long long)(unsigned int)5 == 5LL;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    unsigned char uc = (unsigned char)~0u;
    unsigned short us = (unsigned short)~0u;
    unsigned long long ull = ~0ULL;
    unsigned int ui = ~(unsigned int)0x0f0f0f0fu;
    int ok = uc == 0xffu && us == 0xffffu && ull == 0xffffffffffffffffULL;
    ok = ok && ui == 0xf0f0f0f0u && (ull ^ 0x0f0f0f0f0f0f0f0fULL) == 0xf0f0f0f0f0f0f0f0ULL;
    return ok ? 0 : 1;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
