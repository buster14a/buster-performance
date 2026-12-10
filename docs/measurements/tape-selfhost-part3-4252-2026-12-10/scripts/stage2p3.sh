#!/bin/bash
# stage2p3.sh STAGE1 OUT_DIR: stage2.sh from build/p3-wt (parts 2+3): a partial stage 2 for #4252 (not the gate's, not G1): every unit compiled by STAGE1 with
# the bootstrap's flags less -O3/-Wall/-Werror and without SOURCE_DATE_EPOCH (which sends every unit to the full
# pipeline, #4251), so that the tape path compiles what it takes and the full pipeline the rest; linked as
# tools/ci/selfhost.c links; then stage 2's smoke commands and test-tape, each under a timeout.
set -u
cd /home/user/buster/build/p3-wt || exit 1
stage1=$(realpath "$1"); out=$2
D=/home/user/buster/build/selfhost-4252
mkdir "$out" || exit 1
mapfile -d '' -t flags < $D/flags-tape.argv
./build.sh print-sources > "$out/sources.argv" || exit 1
mapfile -d "" -t sources < "$out/sources.argv"
export LC_ALL=C TZ=UTC
unset SOURCE_DATE_EPOCH
objects=()
i=0
for s in "${sources[@]}"; do
    o="$out/unit-$(printf %04d $i).o"
    timeout 900 "$stage1" --lanes 1 "${flags[@]}" -c -o "$o" "$s" > "$out/unit-$i.log" 2>&1
    st=$?
    printf '%s\t%s\t%s\n' "$s" "$st" "$(readelf -p .comment "$o" 2>/dev/null | grep -c 'buster tape')" >> "$out/units.tsv"
    objects+=("$o")
    i=$((i+1))
done
clang -no-pie "${objects[@]}" -lm -ldl -lpthread -o "$out/compiler" > "$out/link.log" 2>&1
echo "link $?" >> "$out/status.txt"
for c in test-baked-tables test-lexer test-x86-encoder test-branch-sizing test-dataflow test-link test-types test-lanes test-ir test-calling-convention test-diagnostics test-bindings test-x86-semantics; do
    timeout 900 "$out/compiler" $c > "$out/smoke-$c.log" 2>&1
    echo "smoke $c $?" >> "$out/status.txt"
done
timeout 900 "$out/compiler" test-refinement src > "$out/smoke-test-refinement.log" 2>&1
echo "smoke test-refinement $?" >> "$out/status.txt"
timeout 1800 "$out/compiler" test-tape > "$out/test-tape.log" 2>&1
echo "test-tape $?" >> "$out/status.txt"
timeout 600 "$out/compiler" test-tape-stream -w --expect-taken 951 tests/tape-stream/*.c > "$out/test-tape-stream.log" 2>&1
echo "test-tape-stream $?" >> "$out/status.txt"
timeout 300 "$out/compiler" benchmark-builtins > "$out/benchmark-builtins.log" 2>&1
echo "benchmark-builtins $?" >> "$out/status.txt"
echo done >> "$out/status.txt"
