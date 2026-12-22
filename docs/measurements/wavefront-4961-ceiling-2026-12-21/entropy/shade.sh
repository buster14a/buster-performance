#!/usr/bin/env bash
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D/proto"; . ../scripts/corp.sh
"$CLANG" -O3 -march=znver5 -o shade src/shade.c || exit 1
args_for sqlite x; txt="${ARGS[$((${#ARGS[@]}-3))]}"
for s in sqlite raddbg lua; do echo "== $s"; for m in 0 1 2 3 4; do for r in 1 2 3; do taskset -c 2 ./shade trace/$s.ops "$txt" $m; done | sort -k 5 -n | sed -n 2p; done; done
