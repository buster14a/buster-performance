#!/usr/bin/env bash
# pair.sh CORPUS PAD REPS: wf_bench --pair base vs head at one placement, CPU 2, with perf counters. Run under lock.sh.
set -euo pipefail
DIR=~/buster-fast-bench/5331-claude
OUT=/dev/shm/wf5317_claude
rm -rf "$OUT"; mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
c="$1"; pad="$2"; reps="$3"
args_for "$c"
cd "$RUNDIR"
echo "=== $c pad=$pad reps=$reps $(date -u +%FT%TZ) loadavg: $(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
"$DIR/bin/wf_bench" --cpu 2 --reps "$reps" --raw "$DIR/res/raw_${c}_p${pad}.txt" --pair -- \
  base "$DIR/bin_base/buster-wf-cc-p$pad" "${ARGS[@]}" ::: \
  head "$DIR/bin_new/buster-wf-cc-p$pad" "${ARGS[@]}" 2>&1 | grep -v "^sample"
for arm in base new; do
  echo "--- perf stat $arm p$pad (15 runs, user+kernel)"
  taskset -c 2 perf stat -r 15 -x, -e cycles,instructions "$DIR/bin_$arm/buster-wf-cc-p$pad" "${ARGS[@]}" 2>&1 >/dev/null | tail -2
done
echo "loadavg after: $(cat /proc/loadavg)"
