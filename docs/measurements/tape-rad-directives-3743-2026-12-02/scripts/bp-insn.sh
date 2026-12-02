#!/usr/bin/env bash
# Instructions (or another event) by symbol, summed over 20 separate recordings of one RAD unit.
# Usage: bp-insn.sh COMPILER OUTFILE UNIT [EVENT]   (under exclusive.sh)
set -uo pipefail
compiler=$(realpath -- "$1"); out=$(realpath -m -- "$2"); unit=$3; event=${4:-instructions:u}
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
cd "$kit/raddebugger/build"
args=("${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-claude-rad-insn.o)
for i in $(seq 1 20); do
    taskset -c 2 perf record -q -e "$event" -c 100003 -o "/dev/shm/3743-claude-rad-insn-$i.data" "$compiler" "${args[@]}" 2>/dev/null
done
for i in $(seq 1 20); do
    perf report -i "/dev/shm/3743-claude-rad-insn-$i.data" --no-children --sort symbol -q --stdio -F sample,sym 2>/dev/null
done | awk '{n=$1; $1=""; s[$0]+=n; t+=n} END {for (k in s) printf "%8d %6.2f%% %s\n", s[k], 100*s[k]/t, k; printf "%8d total\n", t}' | sort -rn > "$out"
rm -f /dev/shm/3743-claude-rad-insn-*.data /dev/shm/3743-claude-rad-insn.o
