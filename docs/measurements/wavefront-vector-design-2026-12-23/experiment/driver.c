// Runs the emitted functions on random contexts against plain C that works lane by lane.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { BASE = 0, FLAG = 8, IDXA = 64, IDXB = 128, VALA = 192, VALB = 256, MASKA = 320, MASKB = 322, G = 384, M = 512, MOUT = 576, GOUT = 640, Z = 1024, D = 5120, V = 5376, ZOUT = 8192, DOUT = 16384, VOUT = 16640, SIZE = 17408 };
int64_t scatter_spilled(uint8_t*), gather_spilled(uint8_t*), store_all_masks(uint8_t*), edge_cycles(uint8_t*), dead_gather(uint8_t*), mask_operands(uint8_t*), gather_last_use(uint8_t*), edge_borrow(uint8_t*), across_builtin(uint8_t*);
static uint64_t seed = 88172645463325252ull;
static uint64_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return seed; }
#define AT(T, o) (*(T*)(c + (o)))
static void vstore(uint8_t* c, uint32_t to, uint32_t from, uint16_t m) { for (int l = 0; l < 16; l++) { if (m >> l & 1) { memcpy(c + to + 4 * l, c + from + 4 * l, 4); } } }
static int64_t around(uint8_t* c, int ng, int nz, int nm)
{
    for (int i = 0; i < nz; i++) { vstore(c, ZOUT + 64 * i, Z + 64 * i, AT(uint16_t, M + 2 * (i % nm))); }
    for (int i = 0; i < nz; i++) { vstore(c, ZOUT + 64 * i, Z + 64 * i, AT(uint16_t, M + 2 * ((i + 3) % nm))); }
    for (int i = 0; i < nz; i++) { vstore(c, ZOUT + 64 * i, Z + 64 * i, AT(uint16_t, M + 2 * ((i + 5) % nm))); }
    for (int i = 0; i < nm; i++) { AT(uint16_t, MOUT + 2 * i) = AT(uint16_t, M + 2 * i); }
    uint64_t s = AT(uint64_t, G);
    for (int r = 0; r < 3; r++) { for (int i = 1; i < ng; i++) { s += AT(uint64_t, G + 8 * i); } }
    return (int64_t)s;
}
static int64_t want(int which, uint8_t* c)
{
    const int b = AT(int64_t, FLAG) != 0;
    int32_t* const t = AT(int32_t*, BASE);
    const int32_t* const ix = &AT(int32_t, b ? IDXB : IDXA);
    const int32_t* const va = &AT(int32_t, b ? VALB : VALA);
    const uint16_t m = AT(uint16_t, b ? MASKB : MASKA);
    int64_t r = 0;
    if (which == 0)
    {
        for (int l = 0; l < 16; l++) { if (m >> l & 1) { t[ix[l]] = va[l]; } }
        for (int l = 0; l < 16; l++) { if (m >> l & 1) { t[va[l]] = ix[l]; } }
        r = around(c, 15, 38, 8);
    }
    else if (which == 1)
    {
        for (int l = 0; l < 16; l++) { AT(int32_t, GOUT + 4 * l) = m >> l & 1 ? t[va[l]] : 0; AT(int32_t, GOUT + 64 + 4 * l) = m >> l & 1 ? t[ix[l]] : 0; }
        r = around(c, 15, 38, 8);
    }
    else if (which == 2) { vstore(c, GOUT, VALA, m); r = around(c, 15, 38, 9); }
    else if (which == 8)
    {
        for (int i = 0; i < 6; i++) { vstore(c, ZOUT + 64 * i, Z + 64 * i, AT(uint16_t, M + 2 * (i % 4))); }
        for (int i = 0; i < 4; i++) { AT(uint16_t, MOUT + 2 * i) = AT(uint16_t, M + 2 * i); }
    }
    else if (which == 6)
    {
        const uint16_t k = AT(uint16_t, MASKA);
        for (int l = 0; l < 16; l++) { AT(int32_t, GOUT + 4 * l) = k >> l & 1 ? t[AT(int32_t, IDXA + 4 * l)] : 0; }
    }
    else if (which == 7)
    {
        const int64_t n = AT(int64_t, FLAG);
        for (int i = 0; i < 36 && n > 0; i++) { vstore(c, ZOUT + 64 * i, Z + 64 * i, AT(uint16_t, M)); }
        for (int i = 0; i < 4; i++) { AT(uint64_t, DOUT + 8 * i) = AT(uint64_t, D + 8 * ((i + n) % 4)); }
        r = n;
    }
    else if (which == 5)
    {
        uint16_t k = 0;
        for (int l = 0; l < 16; l++) { k |= (uint16_t)((m >> l & 1 && AT(int32_t, VALA + 4 * l) < AT(int32_t, VALB + 4 * l)) << l); }
        AT(uint16_t, MOUT + 24) = k & AT(uint16_t, MASKB);
        vstore(c, GOUT, VALA, k);
        r = around(c, 15, 38, 9);
    }
    else if (which == 4) { r = around(c, 15, 38, 8); }
    else
    {
        const int64_t n = AT(int64_t, FLAG);
        for (int i = 0; i < 34; i++) { vstore(c, ZOUT + 64 * i, Z + 64 * (uint32_t)((i + n) % 34), AT(uint16_t, M + 2 * ((i % 9 + n) % 9))); }
        for (int i = 0; i < 9; i++) { AT(uint16_t, MOUT + 2 * i) = AT(uint16_t, M + 2 * ((i + n) % 9)); }
        for (int i = 0; i < 18; i++) { AT(uint64_t, DOUT + 8 * i) = AT(uint64_t, D + 8 * ((i + n) % 18)); }
        for (int i = 0; i < 3; i++) { memcpy(c + VOUT + 16 * i, c + V + 16 * ((i + n) % 3), 16); }
        r = n;
    }
    return r;
}
static void trash(void)
{
    __asm__ volatile("vpternlogd $255,%%zmm0,%%zmm0,%%zmm0\n vmovdqa64 %%zmm0,%%zmm15\n vmovdqa64 %%zmm0,%%zmm16\n vmovdqa64 %%zmm0,%%zmm31\n kxnorq %%k1,%%k1,%%k1\n kxnorq %%k7,%%k7,%%k7\n kxorq %%k0,%%k0,%%k0" ::: "xmm0", "xmm15", "xmm16", "xmm31", "k1", "k7");
}
int main(void)
{
    static const char* const names[9] = { "scatter_spilled", "gather_spilled", "store_all_masks", "edge_cycles", "dead_gather", "mask_operands", "gather_last_use", "edge_borrow", "across_builtin" };
    int64_t (*const fns[9])(uint8_t*) = { scatter_spilled, gather_spilled, store_all_masks, edge_cycles, dead_gather, mask_operands, gather_last_use, edge_borrow, across_builtin };
    uint8_t* const a = aligned_alloc(64, SIZE), * const b = aligned_alloc(64, SIZE);
    static int32_t ta[1024], tb[1024];
    int failed = 0;
    for (int which = 0; which < 9; which++)
    {
        int bad = 0;
        for (int run = 0; run < 20000; run++)
        {
            for (int i = 0; i < SIZE; i += 8) { *(uint64_t*)(a + i) = rnd(); }
            for (int i = 0; i < 1024; i++) { ta[i] = tb[i] = (int32_t)rnd(); }
            for (int i = 0; i < 64; i++) { *(int32_t*)(a + IDXA + 4 * i) &= 1023; }
            if (run % 5 == 0) { *(uint16_t*)(a + MASKA) = run % 2 ? 0xFFFF : 0; }
            // A lane that isn't there may point anywhere.
            for (int s = 0; s < 2 && (which < 2 || which == 6); s++) { for (int l = 0; l < 16; l++) { if (!(*(uint16_t*)(a + MASKA + 2 * s) >> l & 1)) { *(int32_t*)(a + IDXA + 64 * s + 4 * l) = 0x7FFFFFF0; *(int32_t*)(a + VALA + 64 * s + 4 * l) = (int32_t)0x80000000; } } }
            *(int64_t*)(a + FLAG) = which == 3 || which == 7 ? run % 90 : run & 1;
            memcpy(b, a, SIZE);
            *(int32_t**)(a + BASE) = ta; *(int32_t**)(b + BASE) = tb;
            const int64_t w = want(which, b);
            trash();
            const int64_t g = fns[which](a);
            __asm__ volatile("vzeroupper" ::: "memory");
            *(int32_t**)(b + BASE) = ta;
            bad += g != w || memcmp(a, b, SIZE) != 0 || memcmp(ta, tb, sizeof(ta)) != 0;
        }
        printf("%-16s %s (%d of 20000 runs differ)\n", names[which], bad ? "WRONG" : "right", bad);
        failed |= bad != 0;
    }
    return failed;
}
