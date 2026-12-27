#define BUSTER_WF_OPT 1
#include <buster/compiler/c_wavefront.c>
#include "/tmp/claude-0/s/038137940478/scratchpad/c75/walkcmp.h"
static uint64_t rs = 88172645463325252ull;
static uint32_t rnd(uint32_t n) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (uint32_t)((rs >> 20) % n); }
int main(void)
{
    static WfTile t; static uint8_t kb[4096]; t.kind = kb; static const uint8_t K[] = {16,17,18,19,20,21,22,23,32,2,2,3,24,33};
    uint64_t runs = 0, bad = 0, len = 0, inits = 0, early = 0, spans = 0;
    for (uint32_t r = 0; r < 6000000u && bad < 5u; r += 1u)
    {
        const uint32_t start = rnd(70), n = 1u + rnd(r % 4u == 0u ? 400u : 90u), end = start + n, style = rnd(6); uint32_t depth = 0;
        for (uint32_t i = 0; i < end + 80u; i += 1u) t.kind[i] = K[rnd(sizeof(K))];
        if (style) for (uint32_t i = start, p = 0, b = 0, c = 0; i < end; i += 1u)
        {
            // mostly well-formed: brackets that close, few separators outside, now and then one of another kind
            const uint32_t q = rnd(100); uint8_t k = rnd(40) == 0u ? 33 : 2;
            if (q < 12) { k = 16; p++; } else if (q < 26 && p) { k = 17; p--; } else if (q < 29 && style > 2) { k = 20; b++; } else if (q < 34 && b) { k = 21; b--; }
            else if (q < 36 && style > 3) { k = 18; c++; } else if (q < 40 && c) { k = 19; c--; } else if (q < 55 && p) k = 23; else if (q < 57) k = 32; else if (q == 58) k = 23; else if (q == 59 && style == 5) k = 22;
            t.kind[i] = k;
        }
        memset(t.rbrace_b0_mask, 0, 32);
        memset(t.rbrace_b0_mask, 0, 80);
        for (uint32_t i = 0; i < 640u; i += 1u)
        {
            if (t.kind[i] == 18) depth++; else if (t.kind[i] == 19) { depth -= depth != 0u; if (depth == 0u) t.rbrace_b0_mask[i >> 6] |= 1ull << (i & 63); }
        }
        uint32_t h1 = 0, h2 = 0; const uint32_t e1 = old_walk(&t, start, end, &h1), e2 = wf_opt_decl_item_end(&t, start, end, &h2);
        runs++; len += e1 - start; early += e1 != end; inits += h1 != e1;
        if (e1 != e2 || h1 != h2) { bad++; printf("run %u: from %u to %u: old %u %u, new %u %u\n", r, start, end, e1, h1, e2, h2); for (uint32_t i = start; i < end; i++) printf("%u ", t.kind[i]); printf("\n"); }
    }
    printf("%lu lists, %lu differ; mean length %lu, %lu end early, %lu with an initializer\n", runs, bad, len / runs, early, inits);
    return bad != 0;
}
