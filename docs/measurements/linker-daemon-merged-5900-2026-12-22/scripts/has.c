// has: cycles of the ways to look a string up in a pool of strings (buster#5900). usage: has POOL...
#define _GNU_SOURCE
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sched.h>
#include <time.h>
#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <sys/ioctl.h>
#include <unistd.h>
#define L(p, m) _mm512_maskz_loadu_epi8(m, p)
#define EQ(m, v, c) _mm512_mask_cmpeq_epi8_mask(m, v, _mm512_set1_epi8((char)(c)))
#define HEAD const uint64_t left = size - n - at; const __mmask64 k = _bzhi_u64(~0ull, left < 64 ? (uint32_t)left : 64);
#define NULS(o) _mm512_mask_testn_epi8_mask(k, L(p + at + (o), k), L(p + at + (o), k))
typedef int Way(const uint8_t* p, uint64_t size, const uint8_t* s, uint32_t n, uint32_t c);
static int first_last(const uint8_t* p, uint64_t size, const uint8_t* s, uint32_t n, uint32_t c)
{
    int r = !memcmp(p, s, n + 1); (void)c;
    for (uint64_t at = 1; !r && at + n < size; at += 64) { HEAD uint64_t m = NULS(-1) & NULS(n); m = EQ(m, L(p + at, k), s[0]); m = EQ(m, L(p + at + n - 1, k), s[n - 1]);
        for (; !r && m; m &= m - 1) r = !memcmp(p + at + __builtin_ctzll(m), s, n); }
    return r;
}
static int ends(const uint8_t* p, uint64_t size, const uint8_t* s, uint32_t n, uint32_t c)
{
    int r = !memcmp(p, s, n + 1); (void)c;
    for (uint64_t at = 1; !r && at + n < size; at += 64) { HEAD uint64_t m = NULS(-1) & NULS(n);
        for (uint32_t i = 0; m && i < n; i += 1) { uint32_t o = i % 2 ? n - 1 - i / 2 : i / 2; m = EQ(m, L(p + at + o, k), s[o]); } r = m != 0; }
    return r;
}
static int four(const uint8_t* p, uint64_t size, const uint8_t* s, uint32_t n, uint32_t c)
{
    int r = !memcmp(p, s, n + 1); const uint32_t o[4] = { c, n / 4, n / 2, n - 1 - n / 4 };
    for (uint64_t at = 1; !r && at + n < size; at += 64) { HEAD uint64_t m = NULS(-1) & NULS(n) & EQ(k, L(p + at + o[0], k), s[o[0]]) & EQ(k, L(p + at + o[1], k), s[o[1]]) & EQ(k, L(p + at + o[2], k), s[o[2]]) & EQ(k, L(p + at + o[3], k), s[o[3]]);
        for (uint32_t i = 0; m && i < n; i += 1) m = EQ(m, L(p + at + i, k), s[i]); r = m != 0; }
    return r;
}
static int changed(const uint8_t* p, uint64_t size, const uint8_t* s, uint32_t n, uint32_t c)
{
    int r = !memcmp(p, s, n + 1);
    for (uint64_t at = 1; !r && at + n < size; at += 64) { HEAD uint64_t m = NULS(-1) & NULS(n) & EQ(k, L(p + at + c, k), s[c]);
        for (uint32_t i = 0; m && i < n; i += 1) m = EQ(m, L(p + at + i, k), s[i]); r = m != 0; }
    return r;
}
// One load a block: the NULs' and two letters' masks, lined up by shifts; the letters' places are below 63.
static int masks(const uint8_t* p, uint64_t size, const uint8_t* s, uint32_t n, uint32_t c)
{
    const uint32_t a = c < 63 ? c : 0; uint32_t b = n / 2 < 63 ? n / 2 : 62; b = b == a ? (a ? a - 1 : n > 1 ? 1 : 0) : b;
    const __m512i va = _mm512_set1_epi8((char)s[a]), vb = _mm512_set1_epi8((char)s[b]), z0 = _mm512_setzero_si512();
    uint64_t z = 1ull << 63, pa = 0; int r = 0; (void)pa;
    // Bit i of a block's word: byte i. A string starts at bit i + 1 of a NUL at i.
    uint64_t prev = 1ull << 63;
    for (uint64_t at = 0; !r && at < size; at += 64)
    {
        const uint64_t left = size - at; const __mmask64 k = _bzhi_u64(~0ull, left < 64 ? (uint32_t)left : 64);
        const __m512i v = L(p + at, k); z = _mm512_mask_cmpeq_epi8_mask(k, v, z0);
        const uint64_t la = _mm512_mask_cmpeq_epi8_mask(k, v, va), lb = _mm512_mask_cmpeq_epi8_mask(k, v, vb);
        // Letter a of a string whose NUL before is a + 1 bytes back; letter b likewise, b - a bytes further.
        const uint64_t sa = z << (a + 1) | (a + 1 < 64 ? prev >> (63 - a) : 0), sb = z << (b + 1) | prev >> (63 - b);
        uint64_t ma = la & sa, mb = lb & sb;
        // Both letters' marks at the places of the later one; the other one's may be in the block before: taken as there.
        if (ma != 0)
        {
            for (; !r && ma; ma &= ma - 1) { const uint64_t st = at + __builtin_ctzll(ma) - a; r = st + n < size && !memcmp(p + st, s, n + 1); }
        }
        (void)mb; prev = z;
    }
    return r;
}
// The same, with both letters before the branch: the block's strings by their starts, a letter across the block's end taken as there.
static int masks2(const uint8_t* p, uint64_t size, const uint8_t* s, uint32_t n, uint32_t c)
{
    const uint32_t a = c < 63 ? c : 0; uint32_t b = n / 2 < 63 ? n / 2 : 62; b = b == a ? (a ? a - 1 : n > 1 ? 1 : 0) : b;
    const __m512i va = _mm512_set1_epi8((char)s[a]), vb = _mm512_set1_epi8((char)s[b]), z0 = _mm512_setzero_si512();
    uint64_t starts = 1, za = 0, zb = 0; int r = 0; // strings that start in the block before this one, and its letters
    uint64_t ca = 0, cb = 0; (void)za; (void)zb;
    for (uint64_t at = 0; !r && at < size + 64; at += 64)
    {
        const uint64_t left = at < size ? size - at : 0; const __mmask64 k = _bzhi_u64(~0ull, left < 64 ? (uint32_t)left : 64);
        const __m512i v = L(p + at, k); const uint64_t z = _mm512_mask_cmpeq_epi8_mask(k, v, z0), la = _mm512_mask_cmpeq_epi8_mask(k, v, va), lb = _mm512_mask_cmpeq_epi8_mask(k, v, vb);
        // The block before: its starts, with letters a and b after them, which may be in this one.
        if (at != 0)
        {
            uint64_t m = starts & (ca >> a | (a ? la << (64 - a) : 0)) & (cb >> b | (b ? lb << (64 - b) : 0));
            for (; !r && m; m &= m - 1) { const uint64_t st = at - 64 + __builtin_ctzll(m); r = st + n < size && !memcmp(p + st, s, n + 1); }
        }
        static uint64_t carry; if (at == 0) carry = 1; starts = z << 1 | carry; carry = z >> 63; ca = la; cb = lb;
    }
    return r;
}
int main(int argc, char** argv)
{
    cpu_set_t one; CPU_ZERO(&one); CPU_SET(2, &one); sched_setaffinity(0, sizeof(one), &one);
    struct perf_event_attr attr = { .type = PERF_TYPE_HARDWARE, .size = sizeof(attr), .config = PERF_COUNT_HW_CPU_CYCLES, .exclude_kernel = 1 };
    const int fd = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
    static const struct { const char* name; Way* way; } ways[] = { { "first+last, memcmp", first_last }, { "ends inwards", ends }, { "four letters", four }, { "changed letter", changed }, { "one load, a letter", masks }, { "one load, two letters", masks2 } };
    for (int f = 1; f < argc; f += 1)
    {
        FILE* file = fopen(argv[f], "rb"); uint8_t* raw = malloc(1 << 24); uint8_t* p = aligned_alloc(64, 1 << 24); const uint64_t size = fread(raw, 1, (1 << 24) - 64, file); fclose(file); memcpy(p, raw, size); memset(p + size, 0, 64);
        // A string in the middle, a letter of it changed to one that isn't there, and changed back.
        uint64_t at = size / 2; while (p[at - 1] != 0 || strlen((char*)p + at) < 8 || strlen((char*)p + at) > 60) at += 1;
        const uint32_t n = (uint32_t)strlen((char*)p + at); const uint32_t c = 6; uint8_t to[256], back[256]; memcpy(to, p + at, n + 1); memcpy(back, to, n + 1); to[c] = to[c] == 'x' ? 'y' : 'x';
        printf("%s: %llu bytes, \"%.*s\"\n", argv[f], (unsigned long long)size, (int)n - 1, back);
        for (int e = 0; e < 2; e += 1)
        {
            memcpy(p + at, e == 0 ? back : to, n); const uint8_t* s = e == 0 ? to : back;
            for (unsigned w = 0; w < sizeof(ways) / sizeof(ways[0]); w += 1)
            {
                uint64_t best = ~0ull; int r = 0;
                for (int i = 0; i < 60; i += 1) { uint64_t b = 0, x = 0; (void)!read(fd, &b, 8); r += ways[w].way(p, size, s, n, c); (void)!read(fd, &x, 8); best = x - b < best ? x - b : best; }
                memcpy(raw, p + size / 3, 0); printf("  %-7s %-22s %8llu cycles, %5.2f a block, found %d\n", e == 0 ? "changed" : "back", ways[w].name, (unsigned long long)best, (double)best * 64 / (double)size, r);
            }
        }
        memcpy(p + at, back, n);
    }
    return 0;
}
