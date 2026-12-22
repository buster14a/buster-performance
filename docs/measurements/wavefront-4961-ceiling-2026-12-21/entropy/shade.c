// Does vector work queued just before an unpredictable jump run in the shadow of its mispredicts?
// A: one pass over a compiler's real operation stream through one indirect jump per operation, 26-instruction handlers.
// B: a 64-byte lexing step over C text (classify, token masks, compress). Together: one B step before every K-th jump.
// usage: shade STREAM.ops TEXT
#include "pmc.h"
#include <fcntl.h>
#include <immintrin.h>
#include <stdbool.h>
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
static uint8_t out_kind[1u << 17] __attribute__((aligned(64)));
static uint8_t out_len[1u << 17] __attribute__((aligned(64)));
static uint32_t out_data[1u << 17] __attribute__((aligned(64)));
static uint8_t lut_a[128] __attribute__((aligned(64)));
static uint8_t lut_b[128] __attribute__((aligned(64)));
static uint8_t iota[64] __attribute__((aligned(64)));

static inline __attribute__((always_inline)) uint32_t lex_step(const uint8_t* src, uint32_t pos, uint32_t count)
{
    const __m512i v = _mm512_loadu_si512(src + pos);
    const __m512i nx = _mm512_loadu_si512(src + pos + 1u);
    const __m512i cls = _mm512_permutex2var_epi8(_mm512_load_si512(lut_a), v, _mm512_load_si512(lut_a + 64));
    const __m512i first = _mm512_permutex2var_epi8(_mm512_load_si512(lut_b), v, _mm512_load_si512(lut_b + 64));
    const __m512i second = _mm512_permutex2var_epi8(_mm512_load_si512(lut_b), nx, _mm512_load_si512(lut_b + 64));
    const uint64_t ws = _mm512_testn_epi8_mask(cls, cls);
    const uint64_t word = _mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, _mm512_set1_epi8(2));
    const uint64_t two = _mm512_test_epi8_mask(_mm512_and_si512(first, second), _mm512_set1_epi8(0x38));
    const uint64_t punct = ~ws & ~word;
    const uint64_t starts = ((word & ~(word << 1)) | punct) & ~((two & punct) << 1);
    const uint64_t ends = ((word & ~(word >> 1)) | punct) & ~(two & punct);
    const __m512i io = _mm512_load_si512(iota);
    const __m512i sp = _mm512_maskz_compress_epi8(starts, io);
    const __m512i ep = _mm512_maskz_compress_epi8(ends, io);
    const __m512i base = _mm512_set1_epi32((int)pos);
    _mm512_storeu_si512(out_kind + count, _mm512_permutexvar_epi8(sp, cls));
    _mm512_storeu_si512(out_len + count, _mm512_sub_epi8(ep, sp));
    _mm512_storeu_si512(out_data + count, _mm512_add_epi32(base, _mm512_cvtepu8_epi32(_mm512_castsi512_si128(sp))));
    _mm512_storeu_si512(out_data + count + 16u, _mm512_add_epi32(base, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp, 1))));
    return (count + (uint32_t)__builtin_popcountll(starts)) & 0xffffu;
}

#define BODY(K)                                                                                          \
    h##K:                                                                                                \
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
        goto next;                                                                                       \
    }
#define ALL BODY(0) BODY(1) BODY(2) BODY(3) BODY(4) BODY(5) BODY(6) BODY(7) BODY(8) BODY(9) BODY(10) BODY(11) BODY(12) BODY(13) BODY(14) BODY(15) BODY(16) BODY(17) BODY(18) BODY(19) BODY(20) BODY(21) BODY(22) BODY(23) BODY(24) BODY(25) BODY(26) BODY(27) BODY(28) BODY(29) BODY(30) BODY(31) BODY(32) BODY(33) BODY(34) BODY(35) BODY(36) BODY(37) BODY(38) BODY(39) BODY(40) BODY(41) BODY(42)
#define TBL &&h0, &&h1, &&h2, &&h3, &&h4, &&h5, &&h6, &&h7, &&h8, &&h9, &&h10, &&h11, &&h12, &&h13, &&h14, &&h15, &&h16, &&h17, &&h18, &&h19, &&h20, &&h21, &&h22, &&h23, &&h24, &&h25, &&h26, &&h27, &&h28, &&h29, &&h30, &&h31, &&h32, &&h33, &&h34, &&h35, &&h36, &&h37, &&h38, &&h39, &&h40, &&h41, &&h42, &&done

static const uint64_t lut[64] = {1, 2, 3, 4, 5, 6, 7, 8};

#define MAKE(NAME, STEP)                                                                                                                      \
    static __attribute__((noinline)) uint32_t NAME(const Op* ops, const uint8_t* text, uint32_t* tp, uint32_t tlen, uint32_t* tc_io)          \
    {                                                                                                                                         \
        static const void* const tbl[N_CLASS + 1] = {TBL};                                                                                    \
        uint32_t i = 0u;                                                                                                                      \
        uint32_t mc = 0u;                                                                                                                     \
        uint32_t t = *tp;                                                                                                                     \
        uint32_t cnt = *tc_io;                                                                                                                \
        (void)text;                                                                                                                           \
        (void)tlen;                                                                                                                           \
    next:                                                                                                                                     \
        STEP;                                                                                                                                 \
        goto* tbl[ops[i].op];                                                                                                                 \
        ALL                                                                                                                                   \
    done:                                                                                                                                     \
        *tp = t;                                                                                                                              \
        *tc_io = cnt;                                                                                                                         \
        return mc;                                                                                                                            \
    }

MAKE(run_a, (void)0)
MAKE(run_ab1, cnt = lex_step(text, t, cnt); t = (t + 64u) & tlen)
MAKE(run_ab2, cnt = lex_step(text, t, cnt); t = (t + 64u) & tlen; cnt = lex_step(text, t, cnt); t = (t + 64u) & tlen)

static __attribute__((noinline)) void run_b(const uint8_t* text, uint32_t* tp, uint32_t tlen, uint32_t* tc_io, uint32_t n)
{
    uint32_t t = *tp;
    uint32_t cnt = *tc_io;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        cnt = lex_step(text, t, cnt);
        t = (t + 64u) & tlen;
    }
    *tp = t;
    *tc_io = cnt;
}

int main(int argc, char** argv)
{
    struct stat st;
    const int fd = open(argv[1], O_RDONLY);
    if (argc < 3 || fd < 0 || fstat(fd, &st) != 0)
    {
        return 2;
    }
    const uint32_t n = (uint32_t)st.st_size;
    uint8_t* const s = malloc(n);
    if (read(fd, s, n) != (ssize_t)n)
    {
        return 2;
    }
    const int td = open(argv[2], O_RDONLY);
    const uint32_t tsz = 1u << 18; // text that stays in L2
    uint8_t* const text = aligned_alloc(64, tsz + 4096u);
    memset(text, ' ', tsz + 4096u);
    if (td < 0 || pread(td, text, tsz, 2000000) < 1000)
    {
        return 2;
    }
    for (uint32_t c = 0u; c < 128u; c += 1u)
    {
        const bool al = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
        const bool dg = c >= '0' && c <= '9';
        lut_a[c] = (uint8_t)(c <= ' ' ? 0 : al ? 1 : dg ? 2 : 3 + (c & 31u));
        lut_b[c] = (uint8_t)(c == '=' ? 0x18 : c == '-' ? 0x08 : c == '>' ? 0x28 : c == '&' || c == '|' ? 0x20 : 0);
    }
    for (uint32_t i = 0u; i < tsz; i += 1u)
    {
        text[i] &= 127u;
    }
    for (uint32_t i = 0u; i < 64u; i += 1u)
    {
        iota[i] = (uint8_t)i;
    }
    Op* const ops = aligned_alloc(64, ((size_t)n + 64u) * sizeof(Op));
    uint32_t x = 12345u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        x = x * 1664525u + 1013904223u;
        ops[i] = (Op){ .op = s[i], .dst = (uint8_t)(x >> 28), .tok = (uint16_t)i, .l = i > 2u ? ((i - 1u - ((x >> 20) & 1u)) & 4095u) * 8u : 0u, .r = i > 2u ? ((i - 1u) & 4095u) * 8u : 0u, .d = x };
    }
    ops[n].op = 43u;
    const Pmc p = pmc_open(0, 0);
    uint64_t c[6];
    uint32_t t = 0u;
    uint32_t cnt = 0u;
    const int which = argc > 3 ? atoi(argv[3]) : 0;
    // One cold pass per process: a second pass has learned the stream.
    if (which == 0)
    {
        pmc_begin(&p);
        run_a(ops, text, &t, tsz - 1u, &cnt);
        pmc_end(&p, c);
    }
    else if (which == 1 || which == 2)
    {
        run_b(text, &t, tsz - 1u, &cnt, 5000u);
        pmc_begin(&p);
        run_b(text, &t, tsz - 1u, &cnt, n * (uint32_t)which);
        pmc_end(&p, c);
    }
    else
    {
        pmc_begin(&p);
        (which == 3 ? run_ab1 : run_ab2)(ops, text, &t, tsz - 1u, &cnt);
        pmc_end(&p, c);
    }
    static const char* const nm[5] = {"A alone", "B alone, 1 step/op", "B alone, 2 steps/op", "A + 1 step/op", "A + 2 steps/op"};
    printf("%-22s cycles/op %6.2f insns/op %6.2f IPC %.2f misses/op %.3f\n", nm[which], (double)c[0] / n, (double)c[1] / n, (double)c[1] / (double)c[0], (double)c[2] / n);
    return 0;
}
