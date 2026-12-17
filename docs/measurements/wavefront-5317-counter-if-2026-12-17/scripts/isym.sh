#!/usr/bin/env bash
# isym.sh CORPUS: per-symbol instructions:u of both arms at p0 (perf record, 5 runs each), CPU 2. Run under lock.sh.
set -euo pipefail
DIR=~/buster-fast-bench/5331-claude
OUT=/dev/shm/wf5317i_claude
rm -rf "$OUT"; mkdir -p "$OUT"; trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
c="$1"; args_for "$c"; cd "$RUNDIR"
for arm in base new; do
  taskset -c 2 perf record -q -e instructions:u -c 20011 -o "$DIR/res/$arm-$c.data" -- bash -c 'for i in 1 2 3 4 5; do "$@"; done' _ "$DIR/bin_$arm/buster-wf-cc-p0" "${ARGS[@]}" > /dev/null 2>&1
  perf report -i "$DIR/res/$arm-$c.data" --stdio --no-children --comm buster-wf-cc-p0 --sort symbol --show-total-period --percent-limit 0.005 2>/dev/null | grep -E "^ +[0-9]" | awk '{print $2, $NF}' > "$DIR/res/isym_${c}_$arm.txt"
done
