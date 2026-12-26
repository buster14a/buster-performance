#!/usr/bin/env bash
# Run in a scratch directory with the two code trees as arguments.
set -euo pipefail
c=src/buster/compiler/c_wavefront_lower.c
lex=src/buster/compiler/c_wavefront_lex.c
{
cat <<'EOF'
#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define BUSTER_LIKELY(x) (x)
#define BUSTER_WF_CXX 0
EOF
sed -n '/^enum WfTokKind$/,/^};/p' "$2/src/buster/compiler/c_wavefront_base.h"
sed -n '/^static const uint8_t wf_iota64\[/,/^};/p; /^static const uint8_t wf_shift1_64\[/,/^};/p' "$2/$lex"
sed -n '/^typedef struct WfDepths WfDepths;/,/^};/p; /^static .* WfDepths wf_scan_depths(/,/^}/p' "$2/$c"
cat <<'EOF'
enum { CAP = 768, WORDS = CAP / 64 };
typedef struct WfTile WfTile;
struct WfTile
{
    _Alignas(64) uint8_t kind[CAP];
    _Alignas(64) uint8_t paren_depth[CAP];
    _Alignas(64) uint8_t brace_depth[CAP];
    uint64_t semi_mask[WORDS];
    uint64_t comma_mask[WORDS];
    uint64_t rparen_mask[WORDS];
    uint64_t rparen_p0_mask[WORDS];
    uint64_t rbrace_b0_mask[WORDS];
};
EOF
sed -n '/^static inline .* wf_lazy_structure_slice(/,/^}/p' "$1/$c" | sed 's/wf_lazy_structure_slice/reference/'
sed -n '/^static inline .* wf_lazy_structure_slice(/,/^}/p' "$2/$c" | sed 's/wf_lazy_structure_slice/changed/'
cat <<'EOF'
static uint32_t next_word(void)
{
    static uint32_t x = 817;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}
int main(void)
{
    WfTile a;
    WfTile b;
    unsigned long runs = 0;
    for (unsigned base = 0; base <= 128; base += 64)
    {
        for (unsigned n = 0; n <= 512; ++n)
        {
            for (unsigned pass = 0; pass < 128; ++pass)
            {
                memset(&a, 0x55, sizeof(a));
                for (unsigned i = 0; i < n; ++i)
                {
                    uint8_t k = 0;
                    if (pass < 8)
                    {
                        k = (uint8_t)(WF_TOK_LPAREN + pass);
                    }
                    else if (pass < 72)
                    {
                        k = (i == pass - 8u ? WF_TOK_LPAREN : i == 65u + pass ? WF_TOK_RPAREN : WF_TOK_COMMA);
                    }
                    else
                    {
                        const uint32_t u = next_word();
                        k = (uint8_t)((pass & 1u) ? u : WF_TOK_LPAREN + u % 9);
                    }
                    a.kind[base+i] = k;
                }
                memcpy(&b, &a, sizeof(a));
                reference(&a, base, n);
                changed(&b, base, n);
                if (memcmp(&a, &b, sizeof(a)) != 0)
                {
                    fprintf(stderr, "mismatch at %u + %u pass %u\n", base, n, pass);
                    return 1;
                }
                ++runs;
            }
        }
    }
    printf("%lu slices, both depths, five mask arrays, padding and end markers match\n", runs);
    return 0;
}
EOF
} >lazy.c
for cc in clang gcc;do
    "$cc" -std=c17 -O3 -march=native -fsanitize=undefined -fno-sanitize-recover=all -Wall -Wextra -Werror lazy.c -o lazy-"$cc"
    ./lazy-"$cc"
done
