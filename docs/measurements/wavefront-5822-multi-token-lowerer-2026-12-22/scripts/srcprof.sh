#!/usr/bin/env bash
# benchpress side: srcprof.sh BIN "CORPORA" "REPS": instructions, mispredicts and cycles of the stage driver by address; one file a corpus and event in out/sp.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh; mkdir -p out/sp; b="$1"; r=($3); i=0
for c in $2; do
  args_for "$c" "$T/sp_$c.o"; n=${#ARGS[@]}; in="${ARGS[$((n-3))]}"; fl=("${ARGS[@]:0:$((n-3))}")
  for e in instructions:u/200003 branch-misses:u/2003 cycles:u/100003; do
    ev=${e%/*}; per=${e#*/}; k=${ev%%[-:]*}
    taskset -c 2 perf record -q -e "$ev" -c "$per" -o "$T/sp.data" -- "$D/bin-$b/buster-wf" --perf-stages "${r[$i]}" "$in" "$T/sp_$c.o" "${fl[@]}" >/dev/null 2>&1
    { echo "$per ${r[$i]}"; perf script -i "$T/sp.data" -F ip 2>/dev/null | sort | uniq -c; } > "out/sp/${b}_${c}_$k.txt"
  done; i=$((i+1)); rm -f "$T"/sp.data "$T"/sp_*
done; wc -l out/sp/${b}_*.txt | tail -1
