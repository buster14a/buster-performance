#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
round=$1
run() {
    local bundle=$1 workload=$2
    shift 2
    printf '%s %s %s\n' "$(date -u +%FT%TZ)" "$bundle" "$workload"
    ./bench-run.sh "$bundle" "$round" "$workload" "$@" >"logs/$bundle-$workload-r$round.log" 2>&1
    touch "runs/$bundle/$workload/r$round/complete"
}
if [[ $round != 0 ]]; then run source calls base ppnop entry9 body9 tail18; fi
run source arithmetic base rmxp idivsame
run opcache calls base ppnop entry9 body9 tail18
run opcache arithmetic base rmxp idivsame
run cache calls base ppnop
run cache arithmetic base rmxp idivsame
run delivery calls base ppnop entry9 tail18
run delivery arithmetic base rmxp idivsame
run prediction calls base ppnop entry9 tail18
run prediction arithmetic base rmxp idivsame
run cycles calls base ppnop align16 align32 align64 entryfall
printf '%s complete\n' "$(date -u +%FT%TZ)"
