#!/usr/bin/env bash
# Run in a scratch directory with the path to the candidate tree as the argument.
set -euo pipefail
c=$1/src/buster/compiler/c_wavefront_pp.c
{
cat <<'EOF'
#include <immintrin.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BUSTER_WF_CXX 0
EOF
sed -n '/^enum WfTokKind$/,/^};/p' "$1/src/buster/compiler/c_wavefront_base.h"
sed -n '/^static inline bool wf_pp_is_ident_start(/,/^}/p; /^static const uint8_t wf_pp_single_tok\[/,/^};/p; /^static inline uint8_t wf_pp_digraph_kind(/,/^}/p; /^static const uint8_t wf_pp_\(dup\|eq\)_tok\[/,/^};/p; /^#define BUSTER_WF_BODY_SPACE /,/^};/p' "$c"
cat <<'EOF'
static bool white(unsigned c)
{
    return c == 32 || (c >= 9 && c <= 13);
}

static uint64_t checks;

static __attribute__((noinline)) void check(const uint8_t *bp, uint32_t body_bytes, bool initial)
{
    uint32_t want = 0;
    while (want < body_bytes && white(bp[want]))
    {
        ++want;
    }
    bool had_space = initial;
    uint32_t p = 0;
    ++checks;
    while (p < body_bytes)
    {
EOF
sed -n '/^            const uint32_t gap = .*wf_pp_body_class/,/^                } while (p < body_bytes .*wf_pp_body_class/p' "$c"
cat <<'EOF'
                continue;
            }
        if (p != want || c != bp[want] || had_space != (initial || want != 0u) || tag != wf_pp_body_class[bp[want]])
        {
            abort();
        }
        break;
    }
    if (p != want || had_space != (initial || want != 0u))
    {
        abort();
    }
}

int main(void)
{
    unsigned pairs = 0;
    unsigned terminals = 0;
    uint8_t buf[512];
    memset(buf, ' ', sizeof(buf));
    for (unsigned a = 0; a < 256; ++a)
    {
        const unsigned k = wf_pp_body_class[a];
        if ((k == WF_TOK_IDENT) != wf_pp_is_ident_start((uint8_t)a) ||
            (k == BUSTER_WF_BODY_SPACE) != white(a))
        {
            abort();
        }
        terminals += k > BUSTER_WF_BODY_SPACE;
        for (unsigned b = 0; b < 256; ++b)
        {
            if (k > BUSTER_WF_BODY_SPACE &&
                (a >= 128 || wf_pp_single_tok[a] != k || wf_pp_digraph_kind(a, b) ||
                 (b == '=' && wf_pp_eq_tok[a]) || (a == b && wf_pp_dup_tok[a]) ||
                 a == '.' || a == '#' || a == '/' || (a == '-' && b == '>')))
            {
                abort();
            }
            buf[0] = a;
            buf[1] = b;
            ++pairs;
            for (unsigned n = 0; n <= 2; ++n)
            {
                check(buf, n, false);
                check(buf, n, true);
            }
        }
    }
    const uint8_t ws[] = {9, 10, 11, 12, 13, 32};
    for (unsigned off = 0; off < 64; ++off)
    {
        uint8_t *p = buf + off;
        for (unsigned n = 0; n <= 193; ++n)
        {
            for (unsigned i = 0; i < n; ++i)
            {
                p[i] = ws[(i + off) % 6];
            }
            memset(p + n, ' ', 65);
            check(p, n, false);
            for (unsigned c = 0; c < 256; ++c)
            {
                p[n] = (uint8_t)c;
                check(p, n + 1, (off & 1u) != 0u);
            }
        }
    }
    printf("%u byte pairs, %u standalone punctuators, %llu scans match\n", pairs, terminals, (unsigned long long)checks);
    return 0;
}
EOF
} > probe.c
for cc in clang gcc; do
    "$cc" -std=c17 -O3 -march=native -fsanitize=address,undefined -fno-sanitize-recover=all -Wall -Wextra -Werror probe.c -o probe-"$cc"
    ./probe-"$cc"
done
