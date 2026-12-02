#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ../settings.sh
round=$1
for workload in calls tables strings arithmetic closures; do
    printf '%s %s\n' "$(date -u +%FT%TZ)" "$workload"
    ./benchmark.sh current "$round" "$workload" base tuned > "logs/$workload-r$round.log" 2>&1
    touch "runs/current/$workload/r$round/complete"
done
printf '%s speedtest1\n' "$(date -u +%FT%TZ)"
./speedtest.sh "$round" base tuned >"logs/speedtest1-r$round.log" 2>&1
touch "runs/current/speedtest1/r$round/complete"
printf '%s complete\n' "$(date -u +%FT%TZ)"
