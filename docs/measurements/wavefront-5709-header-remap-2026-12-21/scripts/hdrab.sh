#!/bin/bash
# hdrab.sh ROUND SET REPS: one round of warm engines with bin/wf-ab, inside one hold of the lock. Every process
# compiles shell.c (which maps sqlite3.h, 690,725 bytes, at the top of the source arena) on even repetitions and
# wrap.c (#include "sqlite3.c": a header of 9,507,037 bytes) on odd ones, objects on /dev/shm.
#   n.*: one include set; the range is remapped once, at the first repetition, when the system directories, which the
#        first unit appends, change the list's hash.
#   a.*, g.* (the control): the first -I directory is spelled another way on odd repetitions, so every repetition
#        drops the VFS and remaps the header range, as main does.
#   b.*: as a.*, and the remapped range is marked MADV_NOHUGEPAGE again.
# 1 worker on CPU 2 and 8 workers; huge pages as the host has them (always). The order rotates by round.
set -u
cd "$(dirname "$0")"
. ./common.sh
round=${1:?a round}; set_name=${2:?a counter set}
reps=${3:-400}
out=raw/hdr-$set_name/r$round
mkdir -p "$out/reports" "$SHM"
events=$(events_of "$set_name") || exit 1
status=0
hold_notes "$out" before
idle "$out" idle 2 || status=1
labels=(n.w1 a.w1 b.w1 g.w1 n.w8 a.w8 b.w8 g.w8)
n=${#labels[@]}
for ((s = 0; s < n; s += 1)); do
    label=${labels[(s * 3 + round) % n]}
    cpus=$(cpus_of "$label") || exit 1
    env=(BUSTER_WF_AB_ALT="$W/wrap/wrap.c")
    [[ $label != n.* ]] && env+=(BUSTER_WF_AB_FLIP="$sqlite/.")
    [[ $label == b.* ]] && env+=(BUSTER_WF_AB_REMARK=1)
    counted "$out" "$label" "$BIN/allcore" cohort --cpus "$cpus" --loops 1 --label "$label" --out "$out/$label.rows.tsv" --events "$events" \
        --stderr "$out/reports/$label.w%w.txt" \
        -- /usr/bin/env "${env[@]}" /bin/sh -c 'exec "$0" "$@" 1>&2' "$BIN/wf-ab" --bench-warm "$reps" "$sqlite/shell.c" "$SHM/$label.w%w.o" "${OPTIONS[@]}" || { status=1; echo "$label failed" >&2; }
done
echo "$reps" > "$out/reps.txt"
sha256sum "$SHM"/[nabg].w*.o > "$out/objects.txt"
hold_notes "$out" after
if ((status == 0)); then date -u +%FT%TZ > "$out/.done"; fi
exit $status
