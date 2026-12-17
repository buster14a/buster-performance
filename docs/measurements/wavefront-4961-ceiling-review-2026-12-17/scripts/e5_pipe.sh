#!/usr/bin/env bash
# E5: --wf-pipe (2-thread tile pipeline, #5066) on main: 1T on CPU 2 vs pipe on CPUs 2,3. Paired, fresh processes.
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CC="$DIR/base/buster-wf-cc-p0"
WB="$DIR/bin/wf_bench"
OUT=/dev/shm/wf_e5_claude
rm -rf "$OUT"; mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
c="$1"; reps="${2:-9}"
args_for "$c"
cd "$RUNDIR"
"$CC" "${ARGS[@]}"
cmp_ref="$OUT/ref.o"; cp "$OUT/o.o" "$cmp_ref"
taskset -c 2,3 "$CC" --wf-pipe "${ARGS[@]}"
cmp "$OUT/o.o" "$cmp_ref" && echo "pipe object identical to 1T"
# wf_bench pins itself to one CPU; time the 2-CPU variant through taskset inside the timed command and the 1T one too,
# so both arms carry the same launcher.
"$WB" --cpu 4 --reps "$reps" --pair -- \
  "1T_$c" /usr/bin/taskset -c 2 "$CC" "${ARGS[@]}" ::: \
  "pipe2C_$c" /usr/bin/taskset -c 2,3 "$CC" --wf-pipe "${ARGS[@]}" ::: \
  "1T_again_$c" /usr/bin/taskset -c 2 "$CC" "${ARGS[@]}" 2>&1 | grep -v "^sample\|^first"
