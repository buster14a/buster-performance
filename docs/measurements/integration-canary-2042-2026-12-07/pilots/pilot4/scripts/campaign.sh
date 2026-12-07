#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Runs buster#2042's frozen schedule on benchpress, outside the lock: one exclusive.sh acquisition per attempt,
# never one around the series, and a pause between attempts so that waiting CI jobs and sessions take the machine.
#   campaign.sh SCHEDULE.tsv
# An attempt directory that exists is never run again: an interrupted attempt stays as it ended (no retest).
# Touch STOP beside this directory's frozen/ to end the series after the current attempt.
set -uo pipefail
export LC_ALL=C TZ=UTC
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
schedule=$1
pause=${CANARY_PAUSE:-20}
# A pilot outside the frozen experiment names its leases apart: lease-2042-pilot-...
lease_prefix=${CANARY_LEASE_PREFIX:-lease-2042}
export EXCLUSIVE_OWNER=claude-2042
export EXCLUSIVE_TITLE="buster#2042 integration canary calibration (one whole-suite trial per hold)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2042
mkdir -p "$root/attempts"
while IFS=$'\t' read -r order kind trial target; do
    [[ "$order" == order ]] && continue
    [[ -e "$root/STOP" ]] && break
    # Keep out of the nightly window (04:00-07:00 Madrid, 03:00-06:00 UTC in winter).
    while (( 10#$(date -u +%H) >= 3 && 10#$(date -u +%H) < 6 )); do sleep 60; done
    name=$(printf '%03d-%s-%03d' "$order" "$kind" "$trial")
    if [[ "$kind" == slowdown ]]; then name="$name-$target"; fi
    attempt="$root/attempts/$name"
    [[ -e "$attempt" ]] && continue
    mkdir "$attempt"
    lease="$lease_prefix-$name"
    requested=$(date +%s%N)
    status=0
    # The hold stays inside the frozen 150 s lease budget even when a trial hangs.
    "$HOME/buster-fast-bench/exclusive.sh" timeout --kill-after=5s 140s \
        bash "$root/scripts/trial.sh" "$attempt" "$kind" "$trial" "$target" "$lease" > "$attempt/exclusive.log" 2>&1 || status=$?
    released=$(date +%s%N)
    printf 'requested_ns\t%s\nreleased_ns\t%s\nstatus\t%s\nlease_id\t%s\nkind\t%s\ntrial\t%s\ntarget\t%s\n' \
        "$requested" "$released" "$status" "$lease" "$kind" "$trial" "$target" > "$attempt/wrapper.tsv"
    printf '%s %s status=%s\n' "$(date -u +%FT%TZ)" "$name" "$status"
    sleep "$pause"
done < "$schedule"
date -u +%FT%TZ > "$root/attempts/finished-$(basename "$schedule" .tsv)"
