#!/usr/bin/env bash
# Builds both arms (one hold each), then one hold per corpus and placement, then the stage counters.
set -u
DIR=~/buster-fast-bench/5331-claude
cd "$DIR"; mkdir -p res
for c in sqlite raddbg lua musl; do
  case $c in sqlite) r=41;; raddbg) r=25;; lua) r=41;; musl) r=25;; esac
  for pad in 0 1040 2096; do
    scripts/lock.sh timeout -k 5 500 scripts/pair.sh $c $pad $r > res/pair_${c}_p${pad}.log 2>&1; echo "pair $c $pad $?" >> res/status2
  done
done
for c in sqlite raddbg; do
  scripts/lock.sh timeout -k 5 300 scripts/stages.sh $c > res/stages_$c.log 2>&1; echo "stages $c $?" >> res/status2
done
echo done >> res/status2
