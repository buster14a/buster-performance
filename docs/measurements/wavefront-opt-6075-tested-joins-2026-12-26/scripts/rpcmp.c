#define BUSTER_WF_OPT 1
#include <buster/compiler/c_wavefront.c>
#include "/tmp/claude-0/s/038137940478/scratchpad/c75/walkcmp.h"
static uint64_t rs = 88172645463325252ull;
static uint32_t rnd(uint32_t n) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (uint32_t)((rs >> 20) % n); }
static uint32_t old_rparen(const uint8_t* kinds, uint32_t p, uint32_t limit)
{
    uint32_t depth = 1u;
    while (p < limit && depth > 0u)
    {
        if (kinds[p] == WF_TOK_LPAREN)
        {
            depth += 1u;
        }
        else if (kinds[p] == WF_TOK_RPAREN)
        {
            depth -= 1u;
            if (depth == 0u)
            {
                break;
            }
        }
        p += 1u;
    }
    return p;
}


int main(void)
{
    static uint8_t k[2048]; uint64_t runs = 0, bad = 0, none = 0, far = 0;
    for (uint32_t r = 0; r < 8000000u && bad < 5u; r += 1u)
    {
        const uint32_t p = rnd(70), n = rnd(r % 4u == 0u ? 500u : 80u), end = p + n, odds = 2u + rnd(40);
        for (uint32_t i = 0; i < end + 80u; i += 1u) { const uint32_t q = rnd(odds); k[i] = q == 0u ? 16 : q == 1u ? 17 : 2; }
        const uint32_t limit = rnd(30) == 0u ? p - (p ? rnd(2) : 0u) : end;
        const uint32_t a = old_rparen(k, p, limit), b = wf_opt_find_matching_rparen(k, p, limit);
        runs++; none += a == limit; far += a - p >= 64u; if (a != b) { bad++; printf("p %u limit %u: old %u new %u\n", p, limit, a, b); }
    }
    printf("%lu lists, %lu differ, %lu without a closing one, %lu further than a block\n", runs, bad, none, far); return bad != 0;
}
