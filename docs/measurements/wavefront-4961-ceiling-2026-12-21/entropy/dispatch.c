// How often does a replicated indirect dispatch mispredict on ONE pass over a compiler's op stream?
// usage: dispatch STREAM.ops MODE   MODE 0: one handler per class; 1: merged classes (BIN/CASG/SHIFT/DIV..., statement ops grouped)
#include "pmc.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>

typedef struct Op
{
    uint8_t op;
    uint8_t dst;
    uint16_t tok;
    uint32_t l;
    uint32_t r;
    uint32_t d;
} Op;

#define N_CLASS 43
static uint64_t vals[1u << 12];
static uint64_t mops[1u << 14];

// About 28 instructions: two operand loads, form/type arithmetic, up to two mops, one value.
#define BODY(K)                                                                                          \
    {                                                                                                    \
        const Op* const o = ops + i;                                                                     \
        const uint64_t lv = *(const uint64_t*)((const char*)vals + o->l);                                \
        const uint64_t rv = *(const uint64_t*)((const char*)vals + o->r);                                \
        const uint32_t lt = (uint32_t)lv >> 8;                                                           \
        const uint32_t rt = (uint32_t)rv >> 8;                                                           \
        const uint32_t tc = (lt & 0x70u) != 0u ? 3u : (lt & 7u);                                         \
        const uint64_t m0 = lut[(((uint32_t)lv >> 4) & 3u) * 8u + tc] | ((uint64_t)o->dst << 8) | (lv & 15u) << 12 | (lv >> 32 << 32); \
        mops[mc & 16383u] = m0;                                                                          \
        mc += (uint32_t)((lv & 0x3fu) != o->dst);                                                        \
        const uint32_t rty = (lt | rt) + (K);                                                            \
        mops[mc & 16383u] = (uint64_t)(rty & 0x3fu) | ((uint64_t)o->dst << 8) | (rv & 15u) << 12 | (rv >> 32 << 32); \
        mc += 1u;                                                                                        \
        vals[i & 4095u] = (uint64_t)o->dst | ((uint64_t)(rty & 0xffffffu) << 8);                         \
        i += 1u;                                                                                         \
        __asm__ volatile("" : "+r"(mc));                                                                 \
        goto* tbl[ops[i].op];                                                                            \
    }

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        return 2;
    }
    const int fd = open(argv[1], O_RDONLY);
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0)
    {
        return 2;
    }
    const uint32_t n = (uint32_t)st.st_size;
    uint8_t* const s = malloc(n);
    if (read(fd, s, n) != (ssize_t)n)
    {
        return 2;
    }
    const int mode = atoi(argv[2]);
    // Merged map: BIN CASG DIV SHIFT -> 1; NEG LNOT DEREF ADDR CAST -> by class; statement openers/closers grouped.
    uint8_t map[256];
    for (uint32_t k = 0u; k < 256u; k += 1u)
    {
        map[k] = (uint8_t)k;
    }
    if (mode == 1)
    {
        map[2] = 1;   // CASG
        map[22] = 1;  // DIV
        map[23] = 1;  // SHIFT
        map[9] = 8;   // LNOT with NEG
        map[4] = 3;   // SCRED with SCPUSH
        map[7] = 5;
        map[6] = 5;
        map[27] = 24; // WHILE
        map[28] = 24;
        map[29] = 24;
        map[30] = 24;
        map[31] = 24;
        map[33] = 24;
        map[32] = 26;
        map[38] = 36;
        map[39] = 36;
        map[34] = 35;
    }
    Op* const ops = aligned_alloc(64, ((size_t)n + 64u) * sizeof(Op));
    uint32_t x = 12345u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        x = x * 1664525u + 1013904223u;
        ops[i].op = map[s[i]];
        ops[i].dst = (uint8_t)(x >> 28);
        ops[i].tok = (uint16_t)i;
        ops[i].l = i > 2u ? ((i - 1u - ((x >> 20) & 1u)) & 4095u) * 8u : 0u;
        ops[i].r = i > 2u ? ((i - 1u) & 4095u) * 8u : 0u;
        ops[i].d = x;
    }
    ops[n].op = 43u;
    static const uint64_t lut[64] = {1, 2, 3, 4, 5, 6, 7, 8};
    const Pmc p = pmc_open(0x43C2 | 0, 0); // PMCx0C2 all retired branches; replaced below by indirect mispredicts when known
    for (uint32_t rep = 0u; rep < 3u; rep += 1u)
    {
        uint64_t c[6];
        static const void* const tbl[N_CLASS + 1] = {
            &&h0, &&h1, &&h2, &&h3, &&h4, &&h5, &&h6, &&h7, &&h8, &&h9, &&h10, &&h11, &&h12, &&h13, &&h14, &&h15, &&h16, &&h17, &&h18, &&h19, &&h20, &&h21, &&h22, &&h23,
            &&h24, &&h25, &&h26, &&h27, &&h28, &&h29, &&h30, &&h31, &&h32, &&h33, &&h34, &&h35, &&h36, &&h37, &&h38, &&h39, &&h40, &&h41, &&h42, &&done};
        uint32_t i = 0u;
        uint32_t mc = 0u;
        pmc_begin(&p);
        goto* tbl[ops[0].op];
#define H(K) h##K : BODY(K)
        H(0) H(1) H(2) H(3) H(4) H(5) H(6) H(7) H(8) H(9) H(10) H(11) H(12) H(13) H(14) H(15) H(16) H(17) H(18) H(19) H(20) H(21) H(22) H(23)
        H(24) H(25) H(26) H(27) H(28) H(29) H(30) H(31) H(32) H(33) H(34) H(35) H(36) H(37) H(38) H(39) H(40) H(41) H(42)
    done:
        pmc_end(&p, c);
        printf("mode %d pass %u ops %u: cycles/op %.2f insns/op %.2f mispredicts/op %.4f (total cycles %.3f M, mispredicts %.1f K) mc %u\n", mode, rep, n,
               (double)c[0] / n, (double)c[1] / n, (double)c[2] / n, (double)c[0] / 1e6, (double)c[2] / 1e3, mc);
    }
    return 0;
}
