#!/bin/bash
# Each measurement in a hold of its own, with a pause behind it for whoever waits.
cd /dev/shm/replay-4961-claude
export EXCLUSIVE_OWNER=claude-replay-4961 EXCLUSIVE_TITLE="Whole-function replay (#4961)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4961
k7="alone far_0 far_1 near_0 near_1 near_2 near_3 near_4 near_5 near_6 near_7"
h() { ~/buster-fast-bench/exclusive.sh timeout -k 5 $(($2 + 20)) ./measure.sh ./wf "$@" 2>&1 | grep -v '^exclusive.sh' | tail -2; echo "$(date -u +%T) $1"; sleep 5; }
for round in 1 2 3; do
    h raddbg 95; h sqlite3 40; h lnk 95; h sqlite3k7 20 $k7; h raddbg 95
done
h lnk 80
echo ALL DONE
