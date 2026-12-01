#!/usr/bin/env bash
# Planted faults for the identifier hash's fold and the lexer's lookup to 80 bytes: each in turn, built, run against
# test-tape; the tree restored from its commit after each. Usage: faults-ids.sh WORKTREE OUT
set -uo pipefail
cd "$1"; out=$2; : > "$out"
plant() {
    local file=$1 old=$2 new=$3 label=$4
    python3 - "$file" "$old" "$new" <<'PY' || { echo "$label: NOT PLANTED" >> "$out"; return; }
import sys
p, old, new = sys.argv[1:4]
s = open(p).read()
assert s.count(old) == 1, (old, s.count(old))
open(p, 'w').write(s.replace(old, new, 1))
PY
    if ./build.sh --config Release > /dev/null 2>&1; then
        if ./build/compiler test-tape --cross-check > /tmp/faults-ids-test.log 2>&1; then
            echo "$label: SURVIVED" >> "$out"
        else
            echo "$label: caught: $(grep -m1 -iE 'fail|wrong|differ|expected|refused' /tmp/faults-ids-test.log | cut -c1-200)" >> "$out"
        fi
    else
        echo "$label: DID NOT BUILD" >> "$out"
    fi
    git checkout -- "$file"
}
B=src/buster/compiler/c_tape_base.c
F=src/buster/compiler/c_tape_front.c
plant $B '_mm_maskz_loadu_epi8(rest, idents->bytes + old_slots[i].text + 16u)' '_mm_maskz_loadu_epi8(rest & 0, idents->bytes + old_slots[i].text + 16u)' "F1 the grow's rehash without the fold"
plant $F '_bzhi_u64(~UINT64_C(0), length - 16u)' '_bzhi_u64(~UINT64_C(0), length - 17u)' "F2 the lexer's rest compare a byte short"
plant $F '(length <= 16u || front_ident_rest_same(q, length, name_bytes + slots[near].text))' '(length <= 16u || true)' "F3 the near probe without the rest compare"
plant $F 'return length <= BUSTER_FRONT_IDENT_INLINE && _mm512' 'return length <= 96u && _mm512' "F4 the lexer's compare taken to 96 bytes"
plant $F 'found = found && front_ident_rest_same(q, length, name_bytes + slot->text);' 'found = found && (front_ident_rest_same(q, length, name_bytes + slot->text) || true);' "F5 the pair's match without the rest compare"
plant $B 'uint32_t at = tape_ident_hash(tape_ident_fold(first32), length) & idents->mask & ~1u;' 'uint32_t at = tape_ident_hash(_mm256_castsi256_si128(first32), length) & idents->mask & ~1u;' "F6 the table's own lookup without the fold"
./build.sh --config Release > /dev/null 2>&1
echo done >> "$out"
