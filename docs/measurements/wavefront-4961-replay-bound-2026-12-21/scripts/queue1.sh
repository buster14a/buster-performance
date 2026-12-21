#!/usr/bin/env bash
# The sqlite3.c series: each step takes the lock for itself.
ROOT="$HOME/buster-fast-bench/replay-main-claude"
cd "$ROOT"
L="timeout 500 scripts/lock.sh"
$L scripts/build.sh || { echo "build failed"; exit 1; }
for r in 1 2 3; do
  for e in 0 1; do $L scripts/census.sh sqlite "e${e}_$r" "$e" || echo "census sqlite e${e}_$r failed"; done
done
$L scripts/census.sh sqlite e2_1 2
$L scripts/stages.sh sqlite
echo "queue1 done"
