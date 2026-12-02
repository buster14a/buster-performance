#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
for round in 0 1 2; do
    "$lock" timeout -k 5 150 ./current-round.sh "$round" >"logs/current-round-$round.log" 2>&1
done
