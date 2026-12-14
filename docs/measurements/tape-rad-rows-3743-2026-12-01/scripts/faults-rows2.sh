#!/usr/bin/env bash
# The row run's faults that survived the first campaign, against test-tape with the tests added for them.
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
        if ! ./build/compiler test-tape --cross-check > /tmp/faults-rows2-test.log 2>&1; then
            echo "$label: caught by test-tape: $(grep -m1 '^test-tape: ' /tmp/faults-rows2-test.log | cut -c1-220)" >> "$out"
        else
            echo "$label: SURVIVED test-tape" >> "$out"
        fi
    else
        echo "$label: DID NOT BUILD" >> "$out"
    fi
    git checkout -- "$file"
}
F=src/buster/compiler/c_tape_cc.c
plant $F 'tape_cc_enum_conversion(cc, value_type, member->type);' 'tape_cc_enum_conversion(cc, value_type, value_type);' "F2 an enum's member not asked of another enum's value"
plant $F 'value >= tape_conversion_low[to] && value <= tape_conversion_high[to])' 'value >= tape_conversion_low[to] && value <= tape_conversion_high[to] + 1)' "F4 an integer member's range one past its high"
plant $F '            const int64_t written = to == TAPE_CLASS_BOOL ? value != 0 : value;' '            const int64_t written = value;' "F8 a _Bool member's value not made its truth"
./build.sh --config Release > /dev/null 2>&1
./build/compiler test-tape --cross-check > /tmp/faults-rows2-clean.log 2>&1 && echo "clean: $(grep -m1 'programs ran' /tmp/faults-rows2-clean.log | cut -c1-120)" >> "$out" || echo "clean: FAILED" >> "$out"
echo done >> "$out"
