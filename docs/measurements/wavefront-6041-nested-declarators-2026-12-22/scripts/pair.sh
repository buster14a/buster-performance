#!/usr/bin/env bash
# pair.sh PAD COPIES REPS CORPUS...: cold processes, base against head at one placement, COPIES fresh files an arm.
D="$HOME/buster-fast-bench/6041-claude"; cd "$D"; P="$1"; K="$2"; R="$3"; shift 3
. scripts/corp.sh
for c in "$@"; do
  args_for "$c" "$T/p1_$c.o"; A1=("${ARGS[@]}"); args_for "$c" "$T/p2_$c.o"; A2=("${ARGS[@]}")
  ( cd "$RUNDIR"; "$D/bin/wf_bench" --reps "$R" --copies "$K" --copy-dir "$T" --raw "$D/out/pair_${P}_$c.raw" --pair -- base "$D/bin/base-cc-p$P" "${A1[@]}" ::: head "$D/bin/head-cc-p$P" "${A2[@]}" 2>&1 | tail -3 | cut -c1-200 | sed "s/^/$c $P: /" )
  rm -f "$T"/p[12]_*
done
