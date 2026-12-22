#!/bin/bash
# hold.sh CORPUS REPS PAD...: one hold: main, head and main again, four fresh copies an arm, at each pad; then counters at the first
D="$HOME/buster-fast-bench/5830-claude-2"; cd "$D"; . ./corp.sh; c=$1; R=$2; shift 2; mkdir -p raw5
for n in "$@"; do
  args_for $c $T/m.o; A=("${ARGS[@]}"); args_for $c $T/h.o; B=("${ARGS[@]}")
  (cd $RUNDIR; "$D/wf_bench" --cpu 2 --reps $R --copies 4 --copy-dir $T --raw "$D/raw5/$c-$n.raw" --pair -- main "$D/fmain-$n" "${A[@]}" ::: head "$D/fhead-$n" "${B[@]}" ::: main-again "$D/fmain-$n" "${A[@]}" 2>&1 | grep "^copies |\|^control |" | sed "s/^/$c p$n: /")
done
n=$1; for a in main head; do args_for $c $T/m.o; (cd $RUNDIR; echo "$c counters $a $(taskset -c 2 perf stat -r 8 -x, -e instructions:u,cycles:u,branch-misses:u "$D/f$a-$n" "${ARGS[@]}" 2>&1 >/dev/null | awk -F, '{printf "%s %s ",$3,$1}')"); done
rm -rf $T
