#!/usr/bin/env bash
# pair.sh PLACEMENT CORPUS: cold processes of buster-wf-cc, base against head, 4 fresh copies an arm, 13 rounds. One lock hold.
set -euo pipefail
. "$HOME/buster-fast-bench/5819-claude/scripts/corp.sh"
p="$1"; c="$2"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,5p
args_for "$c" "$T/p1_$c.o"; A1=("${ARGS[@]}"); args_for "$c" "$T/p2_$c.o"; A2=("${ARGS[@]}")
cd "$RUNDIR"; "$ROOT/bin-base/wf_bench" --reps "${REPS:-13}" --copies 4 --copy-dir "$T" --raw "$ROOT/out/pair${TAG:-}_${p}_$c.raw" --pair -- base "$ROOT/bin-base/buster-wf-cc-p$p" "${A1[@]}" ::: head "$ROOT/bin-head/buster-wf-cc-p$p" "${A2[@]}" 2>&1 | cut -c1-260
rm -f "$T"/p[12]_*; cat /proc/loadavg
