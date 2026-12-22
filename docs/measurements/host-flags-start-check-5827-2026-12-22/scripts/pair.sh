#!/usr/bin/env bash
# pair.sh DRIVER PLACEMENT CORPUS: cold processes of base, head and base again (same), 4 fresh copies an arm. One lock hold.
set -euo pipefail
. "$HOME/buster-fast-bench/5827-claude/scripts/corp.sh"
d="$1"; p="$2"; c="$3"; O="$ROOT/out${RUN:-1}"; mkdir -p "$O"; X=()
cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,5p
args_for "$c" "$T/p_$c.o"
if [ "$d" = opt ]; then X=(--wf-opt -O2)
  if [ "$c" != sqlite ]; then A=(); for a in "${ARGS[@]}"; do case "$a" in *.c|-c) ;; *) A+=("$a");; esac; done; mapfile -t F < "$ROOT/out/opt_ok_$c.list"; ARGS=("${A[@]}" -c "${F[@]}"); else ARGS=("${ARGS[@]:1}"); fi
fi
b="buster-wf-$d-p$p"
cd "$RUNDIR"; "$ROOT/bin-base/wf_bench" --reps "${REPS:-13}" --copies 4 --copy-dir "$T" --raw "$O/pair${d}_${p}_$c.raw" --pair -- base "$ROOT/bin-base/$b" "${X[@]}" "${ARGS[@]}" ::: head "$ROOT/bin-head/$b" "${X[@]}" "${ARGS[@]}" ::: same "$ROOT/bin-base/$b" "${X[@]}" "${ARGS[@]}" 2>&1 | cut -c1-260
rm -f "$T"/p_*; cat /proc/loadavg
