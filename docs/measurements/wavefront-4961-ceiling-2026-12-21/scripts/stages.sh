#!/usr/bin/env bash
# usage: stages.sh BIN CORPUS OUT   the stage counters (warm, 5 repetitions) of a single-unit corpus.
set -uo pipefail
. "$HOME/buster-fast-bench/4961-ceiling-claude/scripts/corp.sh"
b="$1"; c="$2"; o="$3"; mkdir -p "$(dirname "$o")"
args_for "$c" "$T/st_$c.o"
n=${#ARGS[@]}; in="${ARGS[$((n-3))]}"; fl=("${ARGS[@]:0:$((n-3))}")
taskset -c 2 "$b" --perf-stages 5 "$in" "$T/st_$c.o" "${fl[@]}" > "$o" 2>&1; echo "exit $?" >> "$o"
rm -f "$T/st_$c.o"
head -16 "$o"; tail -1 "$o"
