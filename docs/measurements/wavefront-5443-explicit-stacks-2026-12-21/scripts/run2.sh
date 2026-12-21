#!/usr/bin/env bash
# The global-initializer head's second commit: rebuild it (one grant), count, then pair2 and its musl runs.
W=$HOME/buster-fast-bench/5443-claude
echo "== build g5 $(git -C $W/g5 log -1 --format=%h) $(date -u)"
$W/lock.sh $W/build.sh g5 0 16 32 48 1040 || { echo "BUILD FAILED"; exit 1; }
$W/perf.sh perf2 > $W/perf2.log 2>&1
$W/pair.sh $W/pair2
$W/musl.sh $W/pair2
echo RUN2-DONE
