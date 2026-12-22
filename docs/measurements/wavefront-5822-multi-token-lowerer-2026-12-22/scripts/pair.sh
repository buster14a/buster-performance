#!/usr/bin/env bash
# benchpress side: pair.sh HEAD COPIES REPS CORPUS...: cold processes, main against HEAD, COPIES fresh files an arm (wf_bench --pair).
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; N="$1"; K="$2"; R="$3"; shift 3
. scripts/corp.sh
B="${BASE:-main}"
[ -x proto/wf_bench ] || "$CLANG" -O2 main/tools/wavefront/wf_bench.c -o proto/wf_bench -lm || exit 1
for c in "$@"; do
  args_for "$c" "$T/p1_$c.o"; A1=("${ARGS[@]}"); args_for "$c" "$T/p2_$c.o"; A2=("${ARGS[@]}")
  ( cd "$RUNDIR"; "$D/proto/wf_bench" --reps "$R" --copies "$K" --copy-dir "$T" --raw "$D/out/pair_${N}_$c${TAG:-}.raw" --pair -- "$B" "$D/bin-$B/buster-wf-cc" "${A1[@]}" ::: "$N" "$D/bin-$N/buster-wf-cc" "${A2[@]}" 2>&1 | sed -n "/^copies |/,\$p" | grep -v "^copies |" | sed "s/^/$c ${TAG:-}: /" | cut -c1-260 )
  rm -f "$T"/p[12]_*
done
