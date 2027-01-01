#!/bin/bash
set -euo pipefail
date -u --iso-8601=ns
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg
test -n "${BUSTER_9700X_HELD:-}"
grep -m1 "^model name" /proc/cpuinfo | grep -F 9700X
ROOT=~/buster-fast-bench/7187-readiness-6b37965b
OUT=$ROOT/neon/trial3
TMP=$(mktemp -d /dev/shm/neon-t3-tiny8.XXXXXXXX)
trap 'rm -rf "$TMP"' EXIT

echo "=== 8-Pad Tiny (int.c bare buster-cc, pair vs cand, n=2 reps=25) ==="
printf "mode\tpad\twall_files\twall_rounds\tcyc_files\tms_pair\tms_cand\n"
for mode in O0 O2; do
    if [ "$mode" = O0 ]; then
        flags=(-O0 -c "$ROOT/int.c" -o "{out}")
    else
        flags=(--wf-opt -O2 -c "$ROOT/int.c" -o "{out}")
    fi
    for pad in 0 528 1056 1584 2112 2640 3168 3696; do
        mkdir -p "$TMP/cp_${mode}_${pad}"
        raw="$OUT/8pad-time/tiny_${mode}_p${pad}.raw"
        out=$(taskset -c 2 "$ROOT/tools/stock" --pair --both-orders --equalize-stack --core-cycles \
            --out-state new --repeat 2 --reps 25 --copies 2 --cpu 2 \
            --copy-dir "$TMP/cp_${mode}_${pad}" --raw "$raw" -- \
            A1 "$OUT/bins/pair/p$pad/buster-cc" "${flags[@]}" ::: \
            B1 "$OUT/bins/cand/p$pad/buster-cc" "${flags[@]}" ::: \
            B2 "$OUT/bins/cand/p$pad/buster-cc" "${flags[@]}" ::: \
            A2 "$OUT/bins/pair/p$pad/buster-cc" "${flags[@]}")
        rm -rf "$TMP/cp_${mode}_${pad}"
        wf=$(echo "$out" | awk '/both-orders \| time/{for(i=1;i<=NF;i++)if($i=="between-files"){print $(i+1);exit}}')
        wr=$(echo "$out" | awk '/both-orders \| time/{for(i=1;i<=NF;i++)if($i=="between-rounds"){print $(i+1);exit}}')
        cf=$(echo "$out" | awk '/both-orders \| cycles/{for(i=1;i<=NF;i++)if($i=="between-files"){print $(i+1);exit}}')
        ms_a=$(echo "$out" | awk '/^  A1 /{for(i=1;i<=NF;i++)if($i=="mean="){print $(i+1);exit}}')
        ms_b=$(echo "$out" | awk '/^  B1 /{for(i=1;i<=NF;i++)if($i=="mean="){print $(i+1);exit}}')
        printf "%s\t%4d\t%s\t%s\t%s\t%s\t%s\n" "$mode" "$pad" "$wf" "$wr" "$cf" "$ms_a" "$ms_b"
    done
done

echo "=== True Batched ctest220 (220 files in 1 process, pad 0, 5 reps each) ==="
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
        res=$(cd "$TMP/bout" && perf stat -r 5 -x, -e cycles:u,cycles:k,instructions:u,ex_ret_brn_misp:u,page-faults \
            taskset -c 2 "$bin" "$@" -c "${CFILES[@]}" 2>&1 >/dev/null || true)
        printf "%s  " "$name"
        echo "$res" | awk -F, '$1~/^[0-9]/ && $3!="" {printf "%s=%s ", $3, $1} END{print ""}'
    done
}
batched_mode O0 -O0
batched_mode O2 --wf-opt -O2

ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg
date -u --iso-8601=ns
