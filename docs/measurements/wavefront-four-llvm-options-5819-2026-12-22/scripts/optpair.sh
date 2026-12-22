#!/usr/bin/env bash
# optpair.sh PLACEMENT CORPUS: cold buster-wf-opt --wf-opt -O2, base against head, 4 copies, on the units both accept
# (out/opt_ok_*.list, made by optlist.sh; sqlite3.c alone). One lock hold.
set -euo pipefail
. "$HOME/buster-fast-bench/5819-claude/scripts/corp.sh"
p="$1"; c="$2"; args_for "$c"  "$T/op_$c.o"; cat /proc/loadavg
if [ "$c" != sqlite ]; then A=(); for a in "${ARGS[@]}"; do case "$a" in *.c|-c) ;; *) A+=("$a");; esac; done; mapfile -t F < "$ROOT/out/opt_ok_$c.list"; ARGS=("${A[@]}" -c "${F[@]}"); else ARGS=("${ARGS[@]:1}"); fi
cd "$RUNDIR"; "$ROOT/bin-base/wf_bench" --reps "${REPS:-13}" --copies 4 --copy-dir "$T" --raw "$ROOT/out/optpair_${p}_$c.raw" --pair -- base "$ROOT/bin-base/buster-wf-opt-p$p" --wf-opt -O2 "${ARGS[@]}" ::: head "$ROOT/bin-head/buster-wf-opt-p$p" --wf-opt -O2 "${ARGS[@]}" 2>&1 | cut -c1-260
