#!/usr/bin/env bash
# Planted faults for the row run (tape_cc_init_run): each in turn, built, run against test-tape, and where that
# passes, against 400 units of rows_fuzz.py (main's build against the fault's); the tree restored after each.
# Usage: faults-rows.sh WORKTREE BASE_COMPILER FUZZ_DIR OUT
set -uo pipefail
wt=$1; cd "$wt"; base=$2; fuzz=$3; out=$4; : > "$out"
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
        if ! ./build/compiler test-tape --cross-check > /tmp/faults-rows-test.log 2>&1; then
            echo "$label: caught by test-tape: $(grep -m1 '^test-tape: ' /tmp/faults-rows-test.log | cut -c1-200)" >> "$out"
        else
            ( cd "$fuzz" && python3 -I rows_fuzz.py "$base" "$wt/build/compiler" 901 200 > /tmp/faults-rows-f1.txt 2>&1 ) &
            ( cd "$fuzz" && python3 -I rows_fuzz.py "$base" "$wt/build/compiler" 902 200 > /tmp/faults-rows-f2.txt 2>&1 ) &
            wait
            local d=$(( $(grep -c '^DIFFER' /tmp/faults-rows-f1.txt) + $(grep -c '^DIFFER' /tmp/faults-rows-f2.txt) ))
            if [ "$d" -gt 0 ]; then
                echo "$label: caught by the fuzzer: $d differ ($(grep -m1 '^DIFFER' /tmp/faults-rows-f1.txt /tmp/faults-rows-f2.txt | cut -c1-160))" >> "$out"
            else
                echo "$label: SURVIVED (test-tape and 400 fuzzer units)" >> "$out"
            fi
        fi
    else
        echo "$label: DID NOT BUILD" >> "$out"
    fi
    git checkout -- "$file"
}
F=src/buster/compiler/c_tape_cc.c
plant $F 'tape_cc_enum_conversion(cc, value_type, field->inner);' 'tape_cc_enum_conversion(cc, value_type, value_type);' "F1 an enum's bit-field not asked of another enum's value"
plant $F 'tape_cc_enum_conversion(cc, value_type, member->type);' 'tape_cc_enum_conversion(cc, value_type, value_type);' "F2 an enum's member not asked of another enum's value"
plant $F '((uint64_t)value >> (field->bit_width - sign)) == 0 && field->count == 0' '((uint64_t)value >> field->bit_width) == 0 && field->count == 0' "F3 a signed bit-field's sign bit taken by the run"
plant $F 'value >= tape_conversion_low[to] && value <= tape_conversion_high[to])' 'value >= tape_conversion_low[to] && value <= tape_conversion_high[to] + 1)' "F4 an integer member's range one past its high"
plant $F '                else if (field->size == 2u)
                {
                    uint16_t unit;' '                else if (field->size == 3u)
                {
                    uint16_t unit;' "F5 a 2-byte unit written as one byte"
plant $F '        const bool readable = from < TAPE_CLASS_COUNT && tape_class_in(from, BUSTER_TAPE_CLASSES_INTEGER) && !tape_class_in(from, BUSTER_TAPE_CLASSES_UNREAD);' '        const bool readable = from < TAPE_CLASS_COUNT && tape_class_in(from, BUSTER_TAPE_CLASSES_INTEGER);' "F6 an unsigned long's enumerator taken by the run"
plant $F '                tape_dwarf_enumerator_used(cc, word);' '                (void)word;' "F7 an enumerator not marked used for the debug information"
plant $F '            const int64_t written = to == TAPE_CLASS_BOOL ? value != 0 : value;' '            const int64_t written = value;' "F8 a _Bool member's value not made its truth"
plant $F '            cc->pos += after == TAPE_COMMA ? 2u : 1u;' '            cc->pos += 1u;' "F9 the comma left to the walk"
plant $F '            f->high = f->index > f->high ? f->index : f->high;' '            f->high = f->high;' "F10 the frame's highest index not kept"
plant $F '        cc->last = 0;
    }
    return taken;' '        cc->last = cc->last;
    }
    return taken;' "F11 the last operation's shape not cleared"
./build.sh --config Release > /dev/null 2>&1
echo done >> "$out"
