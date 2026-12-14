#!/bin/bash
set -eu -o pipefail
cd "$(dirname "$0")"
mkdir -p source logs
tar xzf source.tar.gz -C source
cd source
git apply ../changes.patch
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-1379 EXCLUSIVE_TITLE="Measure verified CFG construction and whole-driver object equivalence" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1379
"$lock" timeout 480 env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release > ../build.log 2>&1
cd ..
ln -s ../baseline base
ln -s source/build/compiler head
for round in 0 1; do
 sides=(base head); if [[ $round == 1 ]]; then sides=(head base); fi
 for side in "${sides[@]}"; do
   "$lock" timeout 60 taskset -c 2 "./$side" benchmark-ir --instructions 65536 --passes 21 --only cfg > "logs/kernel-$round-$side.out"
 done
done
for load in sqlite lua; do
 for round in 0 1 2; do
  sides=(base head); if ((round%2)); then sides=(head base); fi
  for side in "${sides[@]}"; do bash capture.sh stat "$side" "$load" "$round"; done
  cmp logs/stat-{base,head}-$load-$round.o
 done
done
