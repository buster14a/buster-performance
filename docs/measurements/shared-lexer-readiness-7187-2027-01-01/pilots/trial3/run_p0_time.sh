#!/bin/bash
set -euo pipefail
date -u --iso-8601=ns
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg
test -n "${BUSTER_9700X_HELD:-}"
grep -m1 "^model name" /proc/cpuinfo | grep -F 9700X
ROOT=~/buster-fast-bench/7187-readiness-6b37965b
OUT=$ROOT/neon/trial3
TMP=$(mktemp -d /dev/shm/neon-t3-p0.XXXXXXXX)
trap 'rm -rf "$TMP"' EXIT

CTEST_SHA=$(sha256sum "$ROOT/small/list" | awk '{print $1}')
mkdir -p "$TMP/int1"
cp "$ROOT/int.c" "$TMP/int1/int.c"
echo "$TMP/int1/int.c" > "$TMP/int1.list"
INT1_SHA=$(sha256sum "$TMP/int1.list" | awk '{print $1}')

run_pair() {
    local tag=$1 pfx=$2 lst=$3 sha=$4 cnt=$5 reps=$6 padp=$7
    echo "=== $tag ==="
    mkdir -p "$TMP/cp_$tag" "$TMP/b_$tag"
    cp "$OUT/bins/pair/p0/buster-cc" "$TMP/b_$tag/aa"
    cp "$OUT/bins/cand/p0/buster-cc" "$TMP/b_$tag/bb"
    cp "$OUT/bins/cand/p0/buster-cc" "$TMP/b_$tag/bb"
    cp "$OUT/bins/pair/p0/buster-cc" "$TMP/b_$tag/aa"
    taskset -c 2 "$ROOT/tools/stock" --pair --both-orders --equalize-stack --core-cycles \
        --out-state new --repeat 2 --reps "$reps" --copies 2 --cpu 2 \
        --copy-dir "$TMP/cp_$tag" --raw "$OUT/p0-time/${tag}.raw" -- \
        A1 "$ROOT/tools/tiny" --bin "$TMP/b_$tag/aa" --list "$lst" --expect-list-sha256 "$sha" --expect-count "$cnt" --out "{out}" --keep-last --prefix "$pfx" --pad-ptrs "$padp" --pad-bytes 40 ::: \
        B1 "$ROOT/tools/tiny" --bin "$TMP/b_$tag/bb" --list "$lst" --expect-list-sha256 "$sha" --expect-count "$cnt" --out "{out}" --keep-last --prefix "$pfx" --pad-ptrs "$padp" --pad-bytes 40 ::: \
        B2 "$ROOT/tools/tiny" --bin "$TMP/b_$tag/bb" --list "$lst" --expect-list-sha256 "$sha" --expect-count "$cnt" --out "{out}" --keep-last --prefix "$pfx" --pad-ptrs "$padp" --pad-bytes 40 ::: \
        A2 "$ROOT/tools/tiny" --bin "$TMP/b_$tag/aa" --list "$lst" --expect-list-sha256 "$sha" --expect-count "$cnt" --out "{out}" --keep-last --prefix "$pfx" --pad-ptrs "$padp" --pad-bytes 40 \
        | grep -E "mean=|both-orders"
    rm -rf "$TMP/cp_$tag" "$TMP/b_$tag"
}

run_pair O0-tiny-pair-vs-cand  00 "$TMP/int1.list" "$INT1_SHA" 1 25 2
run_pair O2-tiny-pair-vs-cand  E2 "$TMP/int1.list" "$INT1_SHA" 1 25 1
run_pair O0-ctest-pair-vs-cand 00 "$ROOT/small/list" "$CTEST_SHA" 220 15 2
run_pair O2-ctest-pair-vs-cand E2 "$ROOT/small/list" "$CTEST_SHA" 220 15 1

echo "=== Batched ctest220 (pad 0, 5 reps each, G1 + G2) ==="
mapfile -t CFILES < "$ROOT/small/list"
mkdir -p "$TMP/bout"
batched_mode() {
    local label=$1; shift
    echo "--- Batched $label ---"
    for arm_spec in "cc__:$ROOT/bins/cc/p0/buster-cc" "opt_:$ROOT/bins/opt/p0/buster-cc" "pack:$ROOT/bins/packed/p0/buster-cc" "pr0_:$ROOT/bins/paired/p0/buster-cc" "pair:$OUT/bins/pair/p0/buster-cc" "cand:$OUT/bins/cand/p0/buster-cc"; do
        local name=${arm_spec%%:*} bin=${arm_spec#*:}
        if [ "$label" = O0 ] && [ "$name" = opt_ ]; then continue; fi
        if [ "$label" = O2 ] && [ "$name" = cc__ ]; then continue; fi
        local res
        res=$(perf stat -r 5 -x, -e cycles:u,cycles:k,instructions:u,ex_ret_brn_misp:u,page-faults \
            taskset -c 2 "$bin" "$@" -c "${CFILES[@]}" -o "$TMP/bout/o.o" 2>&1 >/dev/null || true)
        printf "%s  " "$name"
        echo "$res" | awk -F, '$1~/^[0-9]/ && $3!="" {printf "%s=%s ", $3, $1} END{print ""}'
    done
}
batched_mode O0 -O0
batched_mode O2 --wf-opt -O2

ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg
date -u --iso-8601=ns
