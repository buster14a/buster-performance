#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if (( $# == 0 )); then
    export EXCLUSIVE_OWNER=codex-1379 EXCLUSIVE_TITLE="Measure verifier cycle shares before and after merging dominance walks" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3727
    exec "$HOME/buster-fast-bench/exclusive.sh" timeout 220 bash "$PWD/profile.sh" locked
fi
mkdir -p profile/logs
cd profile
ln -sfn ../../1379-windows/source/build/compiler base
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
