#!/usr/bin/env bash
# capture.sh CORPUS REPS PERIOD: IBS op samples (uop-counted, raw registers) of REPS fresh compiles with ASLR off.
# Run under exclusive.sh. Leaves raw_data/CORPUS.data and raw/captures/CORPUS.txt.
set -euo pipefail
source "$(dirname "$0")/corpus.sh"
CORPUS="$1"; REPS="$2"; PER="$3"
mkdir -p "$WORK/raw_data" "$WORK/raw/captures" "$WORK/raw/maps"
TMP="/dev/shm/facts_cap_${CORPUS}_$$"; mkdir -p "$TMP"; trap 'rm -rf "$TMP"; rm -f /dev/shm/wf-addrmap-on' EXIT
set_corpus "$CORPUS"
CMDFILE="$TMP/cmd.txt"
{ echo "@dir=$RUNDIR"; echo "$BIN/buster-wf-cc-map"; printf '%s\n' "${ARGS[@]}"; } > "$CMDFILE"
LOG="$WORK/raw/captures/$CORPUS.txt"
{ echo "=== $CORPUS pre $(date -u +%FT%TZ)"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$LOG"
# Warm-up, then the address map through the same wrapper the capture uses (perf, env -i, setarch -R, parrun).
env -i PATH=/usr/bin setarch x86_64 -R "$BIN/parrun" 3 2 "$CMDFILE" >> "$LOG" 2>&1
touch /dev/shm/wf-addrmap-on
taskset -c 15 perf record -q -e cycles:u -c 1000003 -o "$TMP/warm.data" -- env -i PATH=/usr/bin setarch x86_64 -R "$BIN/parrun" 1 2 "$CMDFILE" > "$TMP/map.out" 2>&1 || true
rm -f /dev/shm/wf-addrmap-on
grep -E '^[ETX]\.' "$TMP/map.out" > "$WORK/raw/maps/$CORPUS.capmap" || true
df="$WORK/raw_data/$CORPUS.data"
taskset -c 15 perf record -q --raw-samples -d -e ibs_op/cnt_ctl=1/ -c "$PER" -o "$df" -- env -i PATH=/usr/bin setarch x86_64 -R "$BIN/parrun" "$REPS" 2 "$CMDFILE" >> "$LOG" 2>&1
touch /dev/shm/wf-addrmap-on
taskset -c 15 perf record -q -e cycles:u -c 1000003 -o "$TMP/warm.data" -- env -i PATH=/usr/bin setarch x86_64 -R "$BIN/parrun" 1 2 "$CMDFILE" > "$TMP/map2.out" 2>&1 || true
rm -f /dev/shm/wf-addrmap-on
grep -E '^[ETX]\.' "$TMP/map2.out" > "$WORK/raw/maps/$CORPUS.capmap2" || true
cmp "$WORK/raw/maps/$CORPUS.capmap" "$WORK/raw/maps/$CORPUS.capmap2" && echo "MAP_STABLE lines=$(wc -l < "$WORK/raw/maps/$CORPUS.capmap")" >> "$LOG"
{ echo "=== $CORPUS post $(date -u +%FT%TZ) reps=$REPS period=$PER bytes=$(stat -c%s "$df")"; cat /proc/loadavg; } >> "$LOG"
tail -n 4 "$LOG"
