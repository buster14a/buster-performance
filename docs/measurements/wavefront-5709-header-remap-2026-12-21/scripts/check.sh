#!/bin/bash
# check.sh: inside one hold of the lock. The strace census of main's two drivers (census.sh), then each arm of the
# patched driver for 4 repetitions on one worker, with its "ab:" line and its objects.
set -u
cd "$(dirname "$0")"
. ./common.sh
out=raw/check
mkdir -p "$out" "$SHM"
status=0
hold_notes "$out" before
rm -rf "$SHM/census"
bash census.sh "$BIN/cc-main" "$BIN/wf-main" "$sqlite" "$W/wrap/wrap.c" "$SHM/census" > "$out/census.txt" 2>&1 || status=1
mkdir -p "$out/census" && cp "$SHM"/census/*.strace "$SHM"/census/*.log "$out/census/" || status=1
for arm in n a b; do
    env=(BUSTER_WF_AB_ALT="$W/wrap/wrap.c")
    [[ $arm != n ]] && env+=(BUSTER_WF_AB_FLIP="$sqlite/.")
    [[ $arm == b ]] && env+=(BUSTER_WF_AB_REMARK=1)
    taskset -c "$CPUS_1" env "${env[@]}" "$BIN/wf-ab" --bench-warm 4 "$sqlite/shell.c" "$SHM/check.$arm.o" "${OPTIONS[@]}" > "$out/check.$arm.txt" 2>&1 || status=1
done
sha256sum "$SHM"/check.*.o "$SHM"/census/*.o > "$out/objects.txt"
hold_notes "$out" after
if ((status == 0)); then date -u +%FT%TZ > "$out/.done"; fi
exit $status
