#!/bin/bash
set -euo pipefail
date -u --iso-8601=ns
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg
test -n "${BUSTER_9700X_HELD:-}"
grep -m1 "^model name" /proc/cpuinfo | grep -F 9700X
ROOT=~/buster-fast-bench/7187-readiness-6b37965b
OUT=$ROOT/neon/trial3
TMP=$(mktemp -d /dev/shm/neon-t3-o0c.XXXXXXXX)
trap 'rm -rf "$TMP"' EXIT
CTEST_SHA=$(sha256sum "$ROOT/small/list" | awk '{print $1}')

echo "=== O0 tiny p1584 recheck (n=4 sets, reps=25) ==="
mkdir -p "$TMP/cp_t1584"
taskset -c 2 "$ROOT/tools/stock" --pair --both-orders --equalize-stack --core-cycles \
    --out-state new --repeat 2 --reps 25 --copies 4 --cpu 2 \
    --copy-dir "$TMP/cp_t1584" --raw "$OUT/8pad-time/tiny_O0_p1584_n4.raw" -- \
    A1 "$OUT/bins/pair/p1584/buster-cc" -O0 -c "$ROOT/int.c" -o "{out}" ::: \
    B1 "$OUT/bins/cand/p1584/buster-cc" -O0 -c "$ROOT/int.c" -o "{out}" ::: \
    B2 "$OUT/bins/cand/p1584/buster-cc" -O0 -c "$ROOT/int.c" -o "{out}" ::: \
    A2 "$OUT/bins/pair/p1584/buster-cc" -O0 -c "$ROOT/int.c" -o "{out}" \
    | grep -E "mean=|both-orders"
rm -rf "$TMP/cp_t1584"

echo "=== 8-Pad O0 ctest220 (pair vs cand, n=2 reps=8, exact tools/tiny --copy-bin-dir) ==="
printf "pad\twall_files\twall_rounds\tcyc_files\tms_pair\tms_cand\n"
for pad in 0 528 1056 1584 2112 2640 3168 3696; do
    mkdir -p "$TMP/cp_$pad" "$TMP/u_$pad"
    for u in 0 1 2 3 4 5 6 7; do
        if [ $((u % 4)) -eq 0 ] || [ $((u % 4)) -eq 3 ]; then
            cp "$OUT/bins/pair/p$pad/buster-cc" "$TMP/u_$pad/u0$u"
        else
            cp "$OUT/bins/cand/p$pad/buster-cc" "$TMP/u_$pad/u0$u"
        fi
    done
    raw="$OUT/8pad-time/ctest_O0_p${pad}.raw"
    cmd=("$ROOT/tools/tiny" --copy-bin-dir "$TMP/u_$pad" --list "$ROOT/small/list" --expect-list-sha256 "$CTEST_SHA" --expect-count 220 --out "{out}" --keep-last --prefix 00 --pad-ptrs 2 --pad-bytes 40)
    out=$(taskset -c 2 "$ROOT/tools/stock" --pair --both-orders --equalize-stack --core-cycles \
        --out-state new --repeat 2 --reps 8 --copies 2 --cpu 2 \
        --copy-dir "$TMP/cp_$pad" --raw "$raw" -- \
        A1 "${cmd[@]}" ::: B1 "${cmd[@]}" ::: B2 "${cmd[@]}" ::: A2 "${cmd[@]}")
    rm -rf "$TMP/cp_$pad" "$TMP/u_$pad"
    wf=$(echo "$out" | awk '/both-orders \| time/{for(i=1;i<=NF;i++)if($i=="between-files"){print $(i+1);exit}}')
    wr=$(echo "$out" | awk '/both-orders \| time/{for(i=1;i<=NF;i++)if($i=="between-rounds"){print $(i+1);exit}}')
    cf=$(echo "$out" | awk '/both-orders \| cycles/{for(i=1;i<=NF;i++)if($i=="between-files"){print $(i+1);exit}}')
    ms_a=$(echo "$out" | awk '/^  A1 /{for(i=1;i<=NF;i++)if($i=="mean="){print $(i+1);exit}}')
    ms_b=$(echo "$out" | awk '/^  B1 /{for(i=1;i<=NF;i++)if($i=="mean="){print $(i+1);exit}}')
    printf "%4d\t%s\t%s\t%s\t%s\t%s\n" "$pad" "$wf" "$wr" "$cf" "$ms_a" "$ms_b"
done

ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg
date -u --iso-8601=ns
