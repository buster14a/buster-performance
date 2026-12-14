#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ../settings.sh
mkdir -p logs compilers
compiler=$PWD/compiler/build/compiler
for ((try=0;try<400;try++)); do
  if [[ -x $compiler ]]; then break; fi
  sleep 2
done
test -x "$compiler"
cp "$compiler" compilers/base
(cd compiler && git apply ../entry-padding.patch)
(cd compiler && BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 "$lock" timeout -k 5 520 ./build.sh --config Release) > logs/build-tuned.log 2>&1
cp "$compiler" compilers/tuned
"$lock" timeout -k 5 210 ./assemble.sh base compilers/base >logs/assemble-base.log 2>&1
"$lock" timeout -k 5 210 ./assemble.sh tuned compilers/tuned >logs/assemble-tuned.log 2>&1
for round in 0 1 2; do
  "$lock" timeout -k 5 150 ./full-round.sh "$round" >"logs/round-$round.log" 2>&1
done
