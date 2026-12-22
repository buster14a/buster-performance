#!/usr/bin/env bash
# medians of cycles and instructions, base and head in turn at placement 0
set -euo pipefail
. "$HOME/buster-fast-bench/5297-enum-claude/corp.sh"; mkdir -p "$T"
for c in "$@"; do args_for $c "$T/s_$c.o"; for r in 1 2 3 4 5 6 7 8 9 10 11; do for t in base head; do
perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u -o "$T/st" taskset -c 2 "$D/bin/$t-0" "${ARGS[@]}"; awk -F, -v c=$c -v t=$t '$3!=""{printf "%s %s %s %s\n",c,t,$3,$1}' "$T/st"; done; done; done > "$D/out/stat.txt"
