#!/usr/bin/env bash
# Eleven faults planted in the fix, one at a time: each is built and `test-tape` run, which must fail.
# Usage: faults.sh [BUSTER_CHECKOUT]   (the checkout must be clean; each fault is taken out again)
set -u
cd "${1:-.}"
log=$(mktemp -d)
run() {
    name=$1; file=$2; old=$3; new=$4; nth=${5:-1}
    python3 - "$file" "$old" "$new" "$nth" <<'PY'
import sys
p, old, new, nth = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
s = open(p).read()
parts = s.split(old)
assert len(parts) - 1 >= nth, (p, old, len(parts) - 1)
open(p, 'w').write(old.join(parts[:nth]) + new + old.join(parts[nth:]))
PY
    if ./build.sh --config Release > "$log/build.log" 2>&1; then
        if ./build/compiler test-tape > "$log/test.log" 2>&1; then echo "MISSED  $name"; else echo "caught  $name: $(grep -m1 'test-tape:' "$log/test.log" | cut -c1-150)"; fi
    else
        echo "nobuild $name"
    fi
    git checkout -q -- "$file"
}
T=src/buster/compiler
gate="    if (!cc->request->quiet)
    {
        tape_cc_bail(cc, reason);
    }"
same="same = tx->size == ty->size && ((tx->inner ^ ty->inner) & ~BUSTER_TAPE_TYPE_CONST) == 0;"
W1="tape_cc_bail_warning(cc, \"a statement's value without an effect (-Wunused-value, -Wunused-result)\");"
B1="tape_cc_bail(cc, \"a statement's value without an effect (-Wunused-value, -Wunused-result)\");"
W2="tape_cc_bail_warning(cc, \"a comma's left operand without an effect (-Wunused-value)\");"
B2="tape_cc_bail(cc, \"a comma's left operand without an effect (-Wunused-value)\");"
W3="tape_cc_bail_warning(cc, \"a comparison of an object with itself (-Wtautological-compare)\");"
B3="tape_cc_bail(cc, \"a comparison of an object with itself (-Wtautological-compare)\");"
run "warning bails ignore -w" $T/c_tape_x86.c "$gate" "    tape_cc_bail(cc, reason);"
run "warning bails never leave" $T/c_tape_x86.c "$gate" "    (void)reason;"
run "vectors never compatible" $T/c_tape_types.c "$same" "same = false;"
run "vectors compatible whatever their size" $T/c_tape_types.c "$same" "same = ((tx->inner ^ ty->inner) & ~BUSTER_TAPE_TYPE_CONST) == 0;"
run "vectors compatible whatever their elements" $T/c_tape_types.c "$same" "same = tx->size == ty->size;"
run "pointees: vectors not asked" $T/c_tape_values.c "                compatible = tape_cc_types_compatible(cc, x, y);
            }
        }" "                compatible = false;
            }
        }"
run "a statement expression's statement: plain bail" $T/c_tape_cc.c "$W1" "$B1" 1
run "an expression statement: plain bail" $T/c_tape_cc.c "$W1" "$B1" 2
run "a statement expression's comma: plain bail" $T/c_tape_cc.c "$W2" "$B2" 1
run "the comma operator: plain bail" $T/c_tape_expr.c "$W2" "$B2" 1
run "a self comparison: plain bail" $T/c_tape_expr.c "$W3" "$B3" 1
./build.sh --config Release > "$log/build.log" 2>&1
./build/compiler test-tape | tail -2
git status --short
