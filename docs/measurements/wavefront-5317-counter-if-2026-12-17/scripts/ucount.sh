#!/usr/bin/env bash
# ucount.sh CORPUS: user-only instructions and cycles, both arms, every placement, 15 runs each, CPU 2. Run under lock.sh.
set -euo pipefail
DIR=~/buster-fast-bench/5331-claude
OUT=/dev/shm/wf5317u_claude
rm -rf "$OUT"; mkdir -p "$OUT"; trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
c="$1"; args_for "$c"; cd "$RUNDIR"
echo "=== ucount $c $(date -u +%FT%TZ) loadavg: $(cat /proc/loadavg)"
for pad in 0 1040 2096; do for arm in ${ARMS:-base new}; do
  printf '%s p%s ' "$arm" "$pad"
  taskset -c 2 perf stat -r 15 -x, -e instructions:u,cycles:u "$DIR/bin_$arm/buster-wf-cc-p$pad" "${ARGS[@]}" 2>&1 >/dev/null | cut -d, -f1,3,4 | tr '\n' ' '; echo
done; done
