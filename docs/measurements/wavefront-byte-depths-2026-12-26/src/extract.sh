#!/usr/bin/env bash
# Extract only the structural scan for full 64-token blocks.
set -eu
c=$1
cat <<'EOF'
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct
{
    uint8_t carry_brace;
    uint8_t carry_paren;
} Carry;
EOF
sed -n '/^static const uint8_t wf_shift1_64\[/,/^};/p' "$2"
sed -n '/^static const uint8_t wf_iota64\[/,/^};/p' "$2"
sed -n '/^typedef struct WfDepths WfDepths;$/,/^};/p; /^static .* WfDepths wf_scan_depths(/,/^}/p' "$c"
cat <<'EOF'
static __attribute__((noinline)) void walk(Carry *eng, const uint8_t *k, uint32_t n, uint8_t *b, uint8_t *p)
{
EOF
sed -n '/^static void wf_structure_tile(/,/^}/p' "$c" |sed -n '/^    const __m512i v_three = /,/^    uint64_t prev_val =/ { /v_three = /d; /prev_val =/d; p; }'
cat <<'EOF'
    for (uint32_t i = 0; i < n; i += 64)
    {
        const __m512i vk = _mm512_load_si512((const void*)(k+i));
        const __mmask64 mb_l = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(18));
        const __mmask64 mb_r = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(19));
        const __mmask64 mp_l = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(16));
        const __mmask64 mp_r = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(17));
EOF
sed -n '/^static void wf_structure_tile(/,/^}/p' "$c" |sed -n '/(uint64_t)_mm512_cmpeq_epi8_mask(vk, v_rbr);/,/^        running = depths.next;/ { /v_rbr);/d; p; }'
cat <<'EOF'
        _mm512_store_si512((void*)(b+i), fb);
        _mm512_store_si512((void*)(p+i), fp);
    }
EOF
sed -n '/^static void wf_structure_tile(/,/^}/p' "$c" |sed -n '/^    pair_bad |= pair_last \&/,/^    eng->carry_paren = (uint8_t)_mm_extract_epi8(running, 8);/ { /pair_bad/d; p; }'
cat <<'EOF'
}
EOF
cat "$3"
