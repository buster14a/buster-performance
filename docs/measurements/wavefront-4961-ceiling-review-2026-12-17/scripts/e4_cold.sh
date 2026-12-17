#!/usr/bin/env bash
# E4: cold buster-wf-cc: user/kernel cycles and instructions, faults, syscalls. CPU 2.
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CC="$DIR/base/buster-wf-cc-p0"
OUT=/dev/shm/wf_e4_claude
rm -rf "$OUT"; mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
for c in "$@"; do
  args_for "$c"
  cd "$RUNDIR"
  "$CC" "${ARGS[@]}"    # warm the page cache and create outputs once
  echo "=== $c: perf stat (15 runs, existing outputs overwritten) ==="
  taskset -c 2 perf stat -r 15 -e cycles:u -e cycles:k -e instructions:u -e instructions:k -e page-faults -e task-clock -- "$CC" "${ARGS[@]}" 2>&1 | grep -E "cycles|instructions|faults|task-clock|elapsed" 
  echo "=== $c: strace -c ==="
  strace -c -f "$CC" "${ARGS[@]}" 2>&1 | head -30
  ls -la "$OUT"/o.o 2>/dev/null | awk '{print "object bytes", $5}' || true
done
