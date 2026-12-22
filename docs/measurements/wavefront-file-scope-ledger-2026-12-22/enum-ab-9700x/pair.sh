#!/usr/bin/env bash
# pair.sh PLACEMENT CORPUS...
set -euo pipefail
. "$HOME/buster-fast-bench/5297-enum-claude/corp.sh"; mkdir -p "$T"; p=$1; shift
for c in "$@"; do args_for $c "$T/a_$c.o"; A1=("${ARGS[@]}"); args_for $c "$T/b_$c.o"; A2=("${ARGS[@]}")
"$D/bin/wf_bench" --cpu 2 --reps 13 --copies 4 --copy-dir "$T" --raw "$D/out/$c-$p.raw" --pair -- base "$D/bin/base-$p" "${A1[@]}" ::: head "$D/bin/head-$p" "${A2[@]}" > "$D/out/$c-$p.txt" 2>&1
cmp "$T/a_$c.o" "$T/b_$c.o" > "$D/out/$c-$p.cmp" 2>&1 && echo same >> "$D/out/$c-$p.cmp" || true; done
