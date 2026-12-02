#!/bin/bash
# Each invocation of locked-run releases the host before the next lane queues.
set -euo pipefail
cd "$(dirname "$0")"
[[ $(cat raw/pilot-a-exit.status) == 0 || $(cat raw/pilot-b-exit.status) == 0 ]]
for set_name in natural-a natural-b; do
    bash ./locked-run.sh 360 natural "$set_name"
done
for set_name in natural-a natural-b; do
    bash ./locked-run.sh 90 units "units-$set_name" "$set_name"
    bash ./locked-run.sh 120 verify "verify-$set_name" "$set_name"
done
