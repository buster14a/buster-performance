#!/usr/bin/env bash
# Faults planted in the lazy function-like macros, one at a time: each is built, then `test-tape` and 300 units of
# macros_fuzz.py (against the tree before) run; one of the two must fail. Usage: faults.sh BUSTER_CHECKOUT BASE FUZZ
set -u
cd "$1"; base=$2; fuzz=$3
if [ -n "$(git status --short)" ]; then echo "the checkout has changes: commit them first"; exit 1; fi
log=$(mktemp -d)
n=0
run() {
    name=$1; file=$2; old=$3; new=$4
    n=$((n + 1))
    python3 - "$file" "$old" "$new" <<'PY'
import sys
p, old, new = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(p).read()
assert s.count(old) == 1, (p, old, s.count(old))
open(p, 'w').write(s.replace(old, new))
PY
    if ./build.sh --config Release > "$log/build.log" 2>&1; then
        test_result="passes"
        timeout 300 ./build/compiler test-tape > "$log/test.log" 2>&1 || test_result="fails: $(grep -m1 'test-tape:' "$log/test.log" | cut -c1-110)"
        cp build/compiler "$log/faulty"
        fuzz_result=$(python3 "$fuzz" "$base" "$log/faulty" $((700 + n)) 300 2>&1 | grep '^seed' | sed -E 's/.*, ([0-9]+) differ.*/\1 differ/')
        if [ "$test_result" = "passes" ] && [ "$fuzz_result" = "0 differ" ]; then echo "MISSED  $name"; else echo "caught  $name: test-tape $test_result; fuzzer $fuzz_result"; fi
    else
        echo "nobuild $name"
    fi
    git checkout -q -- "$file"
}
F=src/buster/compiler/c_tape_front.c
run "a lazy macro never read" $F "    if (__builtin_expect(m != 0 && (F->macros[m].flags & BUSTER_FRONT_MACRO_LAZY) != 0, 0))
    {
        front_macro_read(F, m);" "    if (__builtin_expect(m != 0 && (F->macros[m].flags & BUSTER_FRONT_MACRO_LAZY) != 0 && false, 0))
    {
        front_macro_read(F, m);"
run "the engine's lookup reads nothing" $F "                const uint32_t m = front_macro_use(F, tok.data);
                if (m != 0)
                {
                    front_engine_name(F, &tok, m);" "                const uint32_t m = front_macro_of(F, tok.data);
                if (m != 0)
                {
                    front_engine_name(F, &tok, m);"
run "the fast expansion's lookup reads nothing" $F "    const uint32_t m = F->raw.kinds[at] == TAPE_FRONT_MACRO ? front_macro_use(F, F->raw.data[at]) : 0;" "    const uint32_t m = F->raw.kinds[at] == TAPE_FRONT_MACRO ? front_macro_of(F, F->raw.data[at]) : 0;"
run "a body's __VA_ taken" $F "        const uint64_t bad = (~allowed & ~newline & ~backslash) | (backslash & ~before_newline) | va;" "        const uint64_t bad = (~allowed & ~newline & ~backslash) | (backslash & ~before_newline);"
run "a backslash that splices no line taken" $F "        const uint64_t bad = (~allowed & ~newline & ~backslash) | (backslash & ~before_newline) | va;" "        const uint64_t bad = (~allowed & ~newline & ~backslash) | va;"
run "a spliced newline taken for the line's end" $F "        const uint64_t ends = newline & ~((splices << 1) | spliced);" "        const uint64_t ends = newline;"
run "a splice lost across a block's end" $F "            spliced = splices >> 63;" "            spliced = 0;"
run "a # in a lazy line taken" $F "    0xff, 0xff, 0, 0, 0, 0, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0," "    0xff, 0xff, 0, 0xff, 0, 0, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0,"
run "a / in a lazy line taken" $F "    0xff, 0xff, 0, 0, 0, 0, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0," "    0xff, 0xff, 0, 0, 0, 0, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,"
run "a parameter named twice taken" $F "                ok = lengths[k] != length || memcmp(parameters[k], parameter, length) != 0;" "                ok = true;"
run "a redefinition taken without its comparison" $F "    ok = id != 0 && id != F->id_defined && front_macro_of(F, id) == 0;" "    ok = id != 0 && id != F->id_defined;"
run "a lazy record that keeps the macro's own flags" $F "            macro->flags = (uint8_t)((macro->flags & BUSTER_FRONT_MACRO_DISABLED) | flags);" "            macro->flags = (uint8_t)(macro->flags | flags);"
./build.sh --config Release > "$log/build.log" 2>&1
./build/compiler test-tape | tail -2 | cut -c1-120
git status --short
