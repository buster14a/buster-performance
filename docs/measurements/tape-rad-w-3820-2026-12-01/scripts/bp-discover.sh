#!/usr/bin/env bash
# With the scaffold compiler: find every bail reason RAD's units reach, passing each in turn. Usage: bp-discover.sh COMPILER OUTDIR
set -uo pipefail
compiler=$(realpath -- "$1")
out=$(realpath -m -- "$2")
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
ignore='(-W'
for unit in "${rad_units[@]}"; do
    name=$(basename "$unit")
    for round in $(seq 1 60); do
        rm -f "$out/$name.bails" "$out/$name.o" "$out/$name.passed"
        BUSTER_SCAFFOLD_IGNORE="$ignore" BUSTER_SCAFFOLD_LOG="$out/$name.passed" BUSTER_TEST_TAPE_BAILS="$out/$name.bails" taskset -c 2 "$compiler" "${rad_flags[@]}" "../src/$unit.c" -o "$out/$name.o" > "$out/$name.log" 2>&1
        status=$?
        producer=$(LC_ALL=C readelf -p .comment "$out/$name.o" 2>/dev/null | grep -o 'buster.*' | head -1)
        if [[ -s "$out/$name.bails" ]]; then
            reason=$(head -1 "$out/$name.bails" | cut -f1)
            echo "$name round $round: bail: $reason"
            ignore="$ignore|$reason"
        else
            echo "$name round $round: status=$status producer=${producer:-none}"
            break
        fi
    done
    sort "$out/$name.passed" 2>/dev/null | uniq -c | sort -rn > "$out/$name.passed.counts"
    cat "$out/$name.passed.counts"
done
echo "IGNORE=$ignore"
printf '%s\n' "$ignore" > "$out/ignore.txt"
