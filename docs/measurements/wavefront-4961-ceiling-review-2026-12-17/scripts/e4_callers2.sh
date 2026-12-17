#!/usr/bin/env bash
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CC="${WFCC:-$DIR/base/buster-wf-cc-p0}"
OUT=/dev/shm/wf_e4c_claude
rm -rf "$OUT"; mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
c="$1"; shift
args_for "$c"
cd "$RUNDIR"
"$CC" "${ARGS[@]}"
taskset -c 2 perf record -q -e cycles:u -c 100003 --call-graph dwarf,8192 -o "$OUT/p.data" -- "$CC" "${ARGS[@]}" >/dev/null 2>&1
for s in "$@"; do
  echo "=== callers of $s ==="
  perf report -i "$OUT/p.data" --stdio --no-children -S "$s" -G --max-stack 4 2>/dev/null > "$OUT/c.txt" || true
  grep -v "^$" "$OUT/c.txt" | grep -v "^#" | sed -n '1,60p'
done
