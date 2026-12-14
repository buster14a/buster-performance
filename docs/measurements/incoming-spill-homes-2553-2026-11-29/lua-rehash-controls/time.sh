#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
export EXCLUSIVE_OWNER=codex-2553 EXCLUSIVE_TITLE="Measure two unused phi-edge reloads in Lua rehash at four placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2553
mkdir -p timings
for work in tables arithmetic calls strings closures; do
 args=()
 for mode in head trial; do
  for pad in 0 16 32 48; do
   file="$root/trial-$pad"
   if [[ $mode == head ]]; then file="$root/../2553-qualification/head/lua-$pad"; fi
   args+=(--build "$mode" "$file")
  done
 done
 "$HOME/buster-fast-bench/exclusive.sh" timeout 120 taskset -c 2 ../baseline time-runs --runs 8 --warmups 1 --directory "$root/copies" "${args[@]}" --list "$root/../2826/scripts/$work.lua" > "timings/$work.tmp" 2> "timings/$work.log"
 grep -q 'done, 0 failed processes' "timings/$work.tmp"
 mv "timings/$work.tmp" "timings/$work.txt"
done
