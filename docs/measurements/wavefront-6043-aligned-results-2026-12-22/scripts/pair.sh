#!/usr/bin/env bash
# pair.sh PAD: cold processes, base against head at one placement, four fresh copies an arm.
. ~/buster-fast-bench/6043-claude/scripts/env.sh; cd "$D"; p=$1; bad=0
for c in sqlite shell radbin lnk lua musl raddbg; do
  args_for $c $T/b.o; A=("${ARGS[@]}"); args_for $c $T/h.o; B=("${ARGS[@]}")
  (cd "$RUNDIR"; "$D/bin/wf_bench" --reps 9 --copies 4 --copy-dir "$T" --raw "$D/out/$c-p$p.raw" --pair -- base "$D/bin/base-cc-p$p" "${A[@]}" ::: head "$D/bin/head-cc-p$p" "${B[@]}" > "$D/out/$c-p$p.txt" 2>&1) || { echo "FAIL $c $p"; bad=1; }
done
exit $bad
