#!/usr/bin/env bash
# The six-run series: each step takes the lock for itself.
ROOT="$HOME/buster-fast-bench/replay-main-claude"
cd "$ROOT"
L="timeout 500 scripts/lock.sh"
$L scripts/build.sh || { echo "build failed"; exit 1; }
[ -d inputs/raddebugger ] || { mkdir -p inputs && $L cp -a "$HOME/buster-fast-bench/5673-claude/inputs/raddebugger" inputs/; }
for r in 1 2 3; do $L scripts/census.sh sqlite "e0_$r" 0; done
for r in 1 2; do $L scripts/census.sh sqlite "e1_$r" 1; done
for c in raddbg lnk radbin shell; do
  for r in 1 2; do $L scripts/census.sh "$c" "e0_$r" 0; done
  $L scripts/census.sh "$c" e1_1 1
  $L scripts/stages.sh "$c"
done
$L scripts/stages.sh sqlite
$L scripts/tsc.sh
echo "queue2 done"
