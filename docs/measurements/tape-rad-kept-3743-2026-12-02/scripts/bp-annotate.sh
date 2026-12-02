#!/usr/bin/env bash
# perf annotate of symbols over 40 processes of one small unit compiled with RAD's flags (one recording).
# Usage: bp-annotate.sh COMPILER OUTDIR FILE.c SYMBOL...   (under exclusive.sh)
set -uo pipefail
compiler=$(realpath -- "$1"); out=$(realpath -m -- "$2"); file=$3; shift 3
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p "$out"
cd "$kit/raddebugger/build"
data=/dev/shm/3743-claude-rad-ann.data
printf '%q ' "$compiler" "${rad_flags[@]}" "$file" -o /dev/shm/3743-claude-rad-ann.o > /dev/shm/3743-claude-rad-ann.cmd
taskset -c 2 perf record -q -e cycles:u -c 10007 -o "$data" -- bash -c 'for i in $(seq 1 40); do eval "$(cat /dev/shm/3743-claude-rad-ann.cmd)"; done' 2>/dev/null
perf report -i "$data" --no-children --sort symbol -q --stdio 2>/dev/null | head -30 > "$out/report.txt"
for symbol in "$@"; do
    perf annotate -i "$data" --stdio -s "$symbol" --no-source 2>/dev/null > "$out/$symbol.annotate"
done
rm -f "$data" /dev/shm/3743-claude-rad-ann.o /dev/shm/3743-claude-rad-ann.cmd
echo "annotated: $(ls "$out")"
