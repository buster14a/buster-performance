#!/usr/bin/env bash
# E5b: --wf-pipe against one thread, each arm timed alone (every sample follows a run of the same command), twice over.
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CC="$DIR/base/buster-wf-cc-p0"
WB="$DIR/bin/wf_bench"
OUT=/dev/shm/wf_e5b_claude
rm -rf "$OUT"; mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
c="$1"; reps="${2:-15}"
args_for "$c"
cd "$RUNDIR"
"$CC" "${ARGS[@]}"
for pass in 1 2; do
  "$WB" --cpu 4 --reps "$reps" --label "1T_${c}_pass$pass" -- /usr/bin/taskset -c 2 "$CC" "${ARGS[@]}" 2>&1 | grep -v "^sample" | tail -2
  "$WB" --cpu 4 --reps "$reps" --label "pipe2C_${c}_pass$pass" -- /usr/bin/taskset -c 2,3 "$CC" --wf-pipe "${ARGS[@]}" 2>&1 | grep -v "^sample" | tail -2
done
echo "perf stat, 15 runs each (cycles on all the process's threads):"
taskset -c 2 perf stat -r 15 -x, -e cycles:u -e cycles:k -e task-clock -- "$CC" "${ARGS[@]}" 2>&1 >/dev/null | awk -F, '{printf "1T %s=%.3f ", $3, ($3 ~ /clock/ ? $1 : $1/1e6)}'; echo
taskset -c 2,3 perf stat -r 15 -x, -e cycles:u -e cycles:k -e task-clock -- "$CC" --wf-pipe "${ARGS[@]}" 2>&1 >/dev/null | awk -F, '{printf "pipe %s=%.3f ", $3, ($3 ~ /clock/ ? $1 : $1/1e6)}'; echo
