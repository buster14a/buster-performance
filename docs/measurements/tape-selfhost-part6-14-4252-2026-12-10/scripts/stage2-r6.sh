#!/bin/bash
# stage2.sh STAGE1 OUT_DIR: a partial stage 2 for #4252 (not the gate's): every unit of ./build.sh print-sources of
# the current tree compiled by STAGE1 with the bootstrap's flags less -O3/-Wall/-Werror and with the bootstrap's SOURCE_DATE_EPOCH
# (which sends every unit to the full pipeline, #4251), so that the tape path compiles what it takes and the full
# pipeline the rest; linked as tools/ci/selfhost.c links; then stage 2's smoke commands, test-tape, test-tape-stream and
# benchmark-builtins, each under a timeout. Four units at a time.
set -u
cd /home/user/buster/build/wt-r6 || exit 1
stage1=$(realpath "$1"); out=$2
D=/home/user/buster/build/selfhost-4252
mkdir "$out" || exit 1
mapfile -d '' -t flags < $D/flags-tape.argv
./build.sh print-sources > "$out/sources.argv" || exit 1
mapfile -d "" -t sources < "$out/sources.argv"
export LC_ALL=C TZ=UTC
export SOURCE_DATE_EPOCH=1792454400
one() {
    local i=$1 s=$2 o="$out/unit-$(printf %04d $1).o"
    timeout 900 "$stage1" --lanes 1 "${flags[@]}" -c -o "$o" "$s" > "$out/unit-$i.log" 2>&1
    printf '%s\t%s\t%s\n' "$s" "$?" "$(readelf -p .comment "$o" 2>/dev/null | grep -c 'buster tape')" > "$out/units-$i.tsv"
}
objects=()
i=0
for s in "${sources[@]}"; do
    one $i "$s" &
    objects+=("$out/unit-$(printf %04d $i).o")
    i=$((i+1))
    while [ "$(jobs -r | wc -l)" -ge 4 ]; do wait -n; done
done
wait
for ((j=0; j<i; j++)); do cat "$out/units-$j.tsv" >> "$out/units.tsv"; rm -f "$out/units-$j.tsv"; done
echo "units by tape $(awk -F'\t' '$3>0' "$out/units.tsv" | wc -l) of $i, failed $(awk -F'\t' '$2!=0' "$out/units.tsv" | wc -l)" >> "$out/status.txt"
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
