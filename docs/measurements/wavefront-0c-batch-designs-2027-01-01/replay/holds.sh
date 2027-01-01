#!/bin/bash
# Each measurement in a hold of its own, with a pause behind it for whoever waits. The first run had sqlite3 (3 holds of 40 s, K = 5) and
# sqlite3k7 (3 of 20 s, K = 7, without the groups). This is the second, with the two RAD units after hide.py.
cd /dev/shm/replay-4961-claude
export EXCLUSIVE_OWNER=claude-replay-4961 EXCLUSIVE_TITLE="Whole-function replay (#4961)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4961
h() { ~/buster-fast-bench/exclusive.sh timeout -k 5 $(($2 + 20)) ./measure.sh ./wf "$@" 2>&1 | grep -v '^exclusive.sh' | tail -2; echo "$(date -u +%T) $1"; sleep 5; }
for round in 1 2 3; do h raddbgh 95; h lnkh 60; done
h raddbgh 95
echo ALL DONE
