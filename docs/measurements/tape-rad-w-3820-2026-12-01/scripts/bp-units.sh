#!/usr/bin/env bash
# Compile RAD's five units and the assets with one compiler; print which path wrote each and the bail reasons.
# Usage: bp-units.sh COMPILER OUTDIR
set -uo pipefail
compiler=$(realpath -- "$1")
out=$(realpath -m -- "$2")
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for unit in "${rad_units[@]}"; do
    name=$(basename "$unit")
    rm -f "$out/$name.bails" "$out/$name.o"
    start=$EPOCHREALTIME
    BUSTER_TEST_TAPE_BAILS="$out/$name.bails" taskset -c 2 "$compiler" "${rad_flags[@]}" "../src/$unit.c" -o "$out/$name.o" > "$out/$name.log" 2>&1
    status=$?
    end=$EPOCHREALTIME
    producer=$(LC_ALL=C readelf -p .comment "$out/$name.o" 2>/dev/null | grep -o 'buster.*' | head -1)
    printf '%s\tstatus=%s\tms=%s\tproducer=%s\tbail=%s\n' "$name" "$status" "$(awk -v a="$start" -v b="$end" 'BEGIN{printf "%.2f", (b-a)*1000}')" "${producer:-none}" "$(head -c 300 "$out/$name.bails" 2>/dev/null | tr '\n' ' ')"
    head -c 600 "$out/$name.log"
done
