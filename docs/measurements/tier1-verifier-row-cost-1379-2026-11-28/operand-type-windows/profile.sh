#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p profile/logs
cd profile
ln -sfn ../../baseline base
ln -sfn ../source/build/compiler head
for load in sqlite lua; do
 for round in 1 2; do
  sides=(base head)
  if ((round%2==0)); then sides=(head base); fi
  for side in "${sides[@]}"; do
   bash ../capture-profile.sh profile "$side" "$load" "$round"
  done
 done
done
