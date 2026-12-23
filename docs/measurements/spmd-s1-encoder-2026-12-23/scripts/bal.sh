#!/bin/bash
# bal.sh REPS PAD CORPUS...: one placement, arms main, head, head, main, three fresh copies of each file, every run after itself
. "$HOME/buster-fast-bench/spmd-s1/corp.sh"; cd "$D" || exit 1; R=$1; n=$2; shift 2; mkdir -p raw
for c in "$@"; do L=()
  for a in m1:main h1:head h2:head m2:main; do args_for $c $T/${a%:*}.o; L+=("${a%:*}" "$D/bin/${a#*:}-$n" "${ARGS[@]}" :::); done; unset 'L[-1]'
  (cd $RUNDIR && "$D/wf_bench" --cpu 2 --reps $R --copies 3 --copy-dir $T --raw "$D/raw/$c-$n.raw" --pair -- "${L[@]}" > "$D/raw/$c-$n.txt" 2>&1; echo "$c $n exit $?" >> "$D/raw/done.txt")
done
