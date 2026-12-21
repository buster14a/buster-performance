#!/usr/bin/env bash
# Sweep one corpus across all arms and copies: whole-core cycles per compile on CPU 2, with two warm-up compiles per
# binary/corpus then 3 interleaved rounds. Results in $W/res/sweep/raw.
set -euo pipefail
W=$HOME/buster-fast-bench/5723-opencode-deepseek
C=$1
ROUNDS=${2:-3}
. "$W/scripts/corpus.sh"
A=$W/arms
RES=$W/res/sweep
mkdir -p "$RES/raw" "$RES/logs"
OUT=/dev/shm/5723/sweep/$C; rm -rf "$OUT"; mkdir -p "$OUT"
args_for "$C"; cd "$RUNDIR"
N=$(runs_for "$C")
arms=(stck cnd4 cnd2 alt4 alt2)
copies=(c0 c1 c2 c3)
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults
echo "corpus=$C N=$N runsdir=$RUNDIR" >> "$RES/logs/$C.log"
# Two warm-up compiles of every arm/copy interleaved with the corpus args; also creates the overwrite output files.
for repeat in 1 2; do
  for copy in "${copies[@]}"; do
    for arm in "${arms[@]}"; do
      "$A/$arm/$copy/wf-cc" "${ARGS[@]}" >/dev/null 2>&1 || { echo "warmup fail $C $arm $copy" >&2; exit 1; }
    done
  done
done
perf_m() { # FILE ARM COPY
  local out="$1" arm="$2" copy="$3"
  perf stat -a -C 2 -x, -r 1 -e "$EV" -o "$out" -- \
    taskset -c 2 "$W/bin/spawnn2" "$N" "$A/$arm/$copy/wf-cc" "${ARGS[@]}" >/dev/null 2>>"$RES/logs/$C.log" || return 1
}
for round in $(seq 1 "$ROUNDS"); do
  # Rotate arm order each round to balance ordering; copy order rotates too.
  for ai in 0 1 2 3 4; do
    arm=${arms[$(( (ai + round - 1) % 5 ))]}
    for ci in 0 1 2 3; do
      copy=${copies[$(( (ci + round - 1) % 4 ))]}
      out="$RES/raw/${C}_r${round}_${arm}_${copy}.csv"
      perf_m "$out" "$arm" "$copy" &
      # Run one at a time: perf stat -a counts CPU 2 for the whole core, and concurrent arms would mix.
      wait $!
    done
  done
done
# Object identity on this corpus, each arm in its own fresh output directory so paths/args match.
ID=/dev/shm/5723/identity/$C; rm -rf "$ID"; mkdir -p "$ID"
for arm in "${arms[@]}"; do
  args_for "$C"
  case "$C" in
  lua|musl) mkdir -p "$ID/$arm"; cd "$ID/$arm"; "$A/$arm/c0/wf-cc" "${ARGS[@]}" >/dev/null 2>&1 ;;
  *) args_for "$C"; cd "$RUNDIR"; "$A/$arm/c0/wf-cc" "${ARGS[@]}" >/dev/null 2>&1; cp "$OUT/o.o" "$ID/$arm.o" ;;
  esac
done
if [ "$C" = lua ] || [ "$C" = musl ]; then
  for arm in "${arms[@]}"; do
    (cd "$ID/$arm" && sha256sum *.o | sed "s|  | $arm |" | awk '{print $1}' | sort | sha256sum | cut -d' ' -f1) > "$ID/$arm.sum"
  done
else
  for arm in "${arms[@]}"; do sha256sum "$ID/$arm.o" | cut -d' ' -f1 > "$ID/$arm.sum"; done
fi
for arm in "${arms[@]}"; do echo "$arm $(cat "$ID/$arm.sum")"; done > "$RES/logs/${C}_objects.txt"
echo "done $C"
