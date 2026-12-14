#!/bin/bash
# faults.sh: each planted fault in turn on the change, built and run through test-foreign --cross-check
cd /home/user/buster
S=/tmp/claude-0/s/101086091078/scratchpad
f=src/buster/compiler/foreign_debug.c
for fault in ${FAULTS:-F1 F3 F4 F5}; do
    git checkout -q $f src/buster/compiler/foreign_debug_test.c docs/commands/foreign-debug.md && git apply $S/change.patch || exit 1
    python3 - $f $fault <<'PY'
import sys
p, fault = sys.argv[1], sys.argv[2]
s = open(p).read()
r = {
 'F1': ("    checked->end = fields != 0 ? end : checked->end;", "    checked->end = end;"),
 'F3': ("    const uint64_t start = (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(field_offsets));", "    const uint64_t start = (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(offsets));"),
 'F7': [("_mm512_mask_cmple_epu64_mask(first_same, places,", "_mm512_mask_cmple_epu64_mask(stringed, places,"), ("        const __mmask8 rest = stringed & (__mmask8)~first_same;", "        const __mmask8 rest = first_same & (__mmask8)~first_same;")],
 'F8': ("    ((UINT64_C(1) << R_X86_64_NONE) | ", "    ((UINT64_C(1) << R_X86_64_PC32) | (UINT64_C(1) << R_X86_64_NONE) | "),
 'F9': ("    const __mmask8 symbolized = _mm512_mask_cmplt_epu64_mask(present, indices,", "    const __mmask8 symbolized = (__mmask8)skipped | _mm512_mask_cmplt_epu64_mask(present, indices,"),
 'F10': ("_mm512_mask_cmpeq_epi64_mask(named, classes, _mm512_set1_epi64((int64_t)BUSTER_FOREIGN_DEBUG_LEFT))", "_mm512_mask_cmpeq_epi64_mask(named & fields, classes, _mm512_set1_epi64((int64_t)BUSTER_FOREIGN_DEBUG_LEFT))"),
}[fault]
for old, new in (r if isinstance(r, list) else [r]):
    assert old in s, fault
    s = s.replace(old, new)
open(p, 'w').write(s)
PY
    [ $? -eq 0 ] || { echo "$fault: the fault didn't apply" >> $S/faults.txt; continue; }
    ./build.sh > $S/fault-$fault.build.log 2>&1 || { echo "$fault build failed" >> $S/faults.txt; continue; }
    ./build/compiler test-foreign --cross-check > $S/fault-$fault.log 2>&1
    echo "$fault exit $? $(grep 'foreign DWARF' $S/fault-$fault.log)" >> $S/faults.txt
done
git checkout -q $f src/buster/compiler/foreign_debug_test.c docs/commands/foreign-debug.md && git apply $S/change.patch
echo done >> $S/faults.txt
