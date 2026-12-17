#!/usr/bin/env bash
# Builds both arms (one hold each), then one hold per corpus and placement, then the stage counters.
set -u
DIR=~/buster-fast-bench/5331-claude
cd "$DIR"; mkdir -p res
(cd new && git fetch -q origin claude/wf-counter-if-5331 && git checkout -q 186fa15b1682fae6d4095f6fb4dfdb383fb19a17)
(cd base && git checkout -q 972214c823a577a34f2f395fe4cd633c82a9c16e)
scripts/lock.sh scripts/build_one.sh base > res/build_base.log 2>&1; echo "build base $?" >> res/status
scripts/lock.sh scripts/build_one.sh new > res/build_new.log 2>&1; echo "build new $?" >> res/status
for c in sqlite raddbg lua musl; do
  case $c in sqlite) r=41;; raddbg) r=25;; lua) r=41;; musl) r=25;; esac
  for pad in 0 1040 2096; do
    scripts/lock.sh timeout -k 5 500 scripts/pair.sh $c $pad $r > res/pair_${c}_p${pad}.log 2>&1; echo "pair $c $pad $?" >> res/status
  done
done
for c in sqlite raddbg; do
  scripts/lock.sh timeout -k 5 300 scripts/stages.sh $c > res/stages_$c.log 2>&1; echo "stages $c $?" >> res/status
done
echo done >> res/status
