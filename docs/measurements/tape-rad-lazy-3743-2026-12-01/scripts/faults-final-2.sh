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
run "a body's __VA_ taken" $F "        const uint64_t bad = (~allowed & ~newline & ~backslash) | (backslash & ~before_newline) | va;" "        const uint64_t bad = (~allowed & ~newline & ~backslash) | (backslash & ~before_newline) | (va & 0);"
run "a backslash that splices no line taken" $F "        const uint64_t bad = (~allowed & ~newline & ~backslash) | (backslash & ~before_newline) | va;" "        const uint64_t bad = (~allowed & ~newline & ~backslash) | va;"
run "a spliced newline taken for the line's end" $F "        const uint64_t ends = newline & ~((splices << 1) | spliced);" "        const uint64_t ends = newline & ~(spliced & 0);"
run "a / in a lazy line taken" $F "    0xff, 0xff, 0, 0, 0, 0, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0," "    0xff, 0xff, 0, 0, 0, 0, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,"
run "an object-like macro taken lazily" $F "    ok = ok && *q == '(';
    q += ok ? 1u : 0u;
    // Then the whole line's bytes" "    q += *q == '(' ? 1u : 0u;
    // Then the whole line's bytes"
run "a user's file's macros taken lazily" $F "    bool ok = F->files[F->file_depth - 1u].system != 0;" "    bool ok = true;"
./build.sh --config Release > "$log/build.log" 2>&1
./build/compiler test-tape | tail -2 | cut -c1-120
git status --short
