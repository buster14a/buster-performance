#!/usr/bin/env bash
# Branch mispredictions and instructions in the tape lexer: perf record of ten compiles each, by symbol, and front_lex_text's
# instruction-level samples. Usage: bp-lexmiss.sh COMPILER OUT UNIT...
set -uo pipefail
compiler=$(realpath -- "$1"); out=$(realpath -m -- "$2"); shift 2
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for unit in "$@"; do
    file=../src/$unit.c
    name=$(basename "$file" .c)
    taskset -c 2 perf stat -x, -e cycles:u,instructions:u,branches:u,branch-misses:u -o "$out/$name.stat" -- bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do "$@" -o /dev/shm/3743-claude-rad-lexmiss.o; done' _ "$compiler" "${rad_flags[@]}" "$file" 2>/dev/null
    for ev in branch-misses:u instructions:u; do
        tag=${ev%%:*}
        data=/dev/shm/3743-claude-rad-lexmiss.data
        taskset -c 2 perf record -q -e "$ev" -c 1009 -o "$data" -- bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do "$@" -o /dev/shm/3743-claude-rad-lexmiss.o; done' _ "$compiler" "${rad_flags[@]}" "$file" 2>/dev/null
        perf report -i "$data" --no-children --sort symbol -q --stdio -F overhead,sym 2>/dev/null | head -40 > "$out/$name.$tag.report"
        perf annotate -i "$data" --stdio -s front_lex_text 2>/dev/null > "$out/$name.$tag.lex.annotate"
        rm -f "$data"
    done
    rm -f /dev/shm/3743-claude-rad-lexmiss.o
done
echo done
