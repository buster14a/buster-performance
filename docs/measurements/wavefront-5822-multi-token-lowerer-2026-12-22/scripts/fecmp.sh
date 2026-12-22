#!/usr/bin/env bash
# benchpress side: fecmp.sh "BINS" CORPUS REPS: samples by function of cycles, L1I misses, op-cache misses and L1D load misses (warm stages).
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; c="$2"; reps="$3"; . scripts/corp.sh; mkdir -p out/fe
args_for "$c" "$T/fe_$c.o"; n=${#ARGS[@]}; in="${ARGS[$((n-3))]}"; fl=("${ARGS[@]:0:$((n-3))}")
for b in $1; do for e in cycles:u:200003 L1-icache-load-misses:u:4001 cpu/event=0x8f,umask=0x04,cmask=0,name=ocm/u:40009 L1-dcache-load-misses:u:4001; do
  per=${e##*:}; ev=${e%:*}; k=$(echo "$ev" | tr -c 'a-zA-Z0-9' _ | cut -c1-14)
  taskset -c 2 perf record -q -e "$ev" -c "$per" -o "$T/fe.data" -- "$D/bin-$b/buster-wf" --perf-stages "$reps" "$in" "$T/fe_$c.o" "${fl[@]}" >/dev/null 2>&1
  { echo "per $per reps $reps"; perf report -i "$T/fe.data" --stdio -F sample,symbol 2>/dev/null | grep -E "^ +[0-9]" | awk '{print $1, $NF}'; } > "out/fe/${b}_${c}_$k.txt"
done; done; rm -f "$T"/fe.* "$T"/fe_*; ls out/fe | wc -l
