#!/usr/bin/env bash
set -euo pipefail
WORK=/tmp/b2-5620
REPO=/home/antigravity/buster14a/buster
TC=$(BUSTER_SOURCE_ROOT="$REPO" "$HOME/.cache/buster/ci-tools-2/session-toolchain" layout | tail -n 1)
export PATH="$TC:$PATH"
COMMON=(-std=c17 -O2 -march=x86-64-v3 -maes -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc)

test_fault() {
    local name=$1
    local src_arm=$2
    local find_str=$3
    local repl_str=$4
    local dir="$WORK/fault_$name"
    rm -rf "$dir"
    cp -a "$WORK/arms/$src_arm" "$dir"
    python3 - "$dir/src/buster/compiler/opt/b2_soa.c" "$find_str" "$repl_str" <<'PY'
import sys
from pathlib import Path
p = Path(sys.argv[1])
s = p.read_text()
assert sys.argv[2] in s, f"pattern not found for {sys.argv[2]}"
p.write_text(s.replace(sys.argv[2], sys.argv[3], 1))
PY
    (cd "$dir" && clang "${COMMON[@]}" src/tests/compiler/opt/b2.c -lm -o "$dir/b2")
    if "$dir/b2" --self-test --quiet >/dev/null 2>"$dir/err.txt"; then
        echo "FAIL: planted fault '$name' was NOT caught!"
        exit 1
    else
        echo "CAUGHT '$name': $(head -n 2 "$dir/err.txt" | tr '\n' ' ')"
    fi
    rm -rf "$dir"
}

# W9 planted faults:
test_fault w9_reads_vs_needed W9 'at == keep[dst] ? reads : needed' 'reads'
test_fault w9_no_inherit      W9 "_mm512_or_si512(live, inherit)" "_mm512_or_si512(live, _mm512_and_si512(inherit, _mm512_setzero_si512()))"
test_fault w9_inherit_unmasked W9 '_mm512_andnot_si512(_mm512_load_si512(loop_defs + (size_t)lid[up] * hwords + w),' '_mm512_andnot_si512(_mm512_setzero_si512(),'
test_fault w9_bad_join_route  W9 'if (rank[other] < ri ? route[other] != dst : rank[other] != UINT32_MAX)' 'if (rank[other] >= ri && rank[other] != UINT32_MAX)'
test_fault w9_trunc_tail      W9 'const __mmask8 part = w + 8u < words ? 0xFFu : (__mmask8)(0xFFu >> (hwords - words));' 'const __mmask8 part = w == 0u ? 0xFFu : 0x00u;'
# K5 planted faults:
test_fault k5_no_call_bar     K5 '(hit | (wf_b2_soa_mop_info[m->op].haz & 0xFFFFu)) != 0u' 'hit != 0u'
test_fault k5_no_reader_remap K5 "reader = (users & 14u) != 0u;" "reader = (users & 0u) != 0u;"
test_fault k5_no_term_snap    K5 "term_hv = (_mm_cmpeq_epi32_mask(operands, events) & 14u) != 0u ? hv : term_hv;" "term_hv = (_mm_cmpeq_epi32_mask(operands, events) & 0u) != 0u ? hv : term_hv;"
echo "ALL 8 PLANTED FAULTS CAUGHT!"
