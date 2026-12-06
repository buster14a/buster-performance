#!/bin/bash
# m16.sh: the census skipped in bodies without a loop or a goto (cand13h, an experiment over cand12): its programs'
# run time against the direct path's build and main's (the two with the thinnest margins and Lua's arithmetic), then
# sqlite3.c's compile by revert, main, cand12 and cand13h.
set -uo pipefail
H=$HOME/buster-fast-bench/3743-claude-homes-cost
cd $H
. scripts/common.sh
scripts/tree.sh cand13h be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6 patches/cand13h.patch || exit 1
rt/setup.sh
RW=/tmp/3743-claude-homes-cost-rt
for c in main cand13h; do grep -q "^$c	" $RW/configs.tsv || printf '%s\t%s\t-\n' $c $c >> $RW/configs.tsv; done
rt/objects.sh main cand13h
for p in calls musl arithmetic; do rt/run.sh $p 21 direct main cand13h; done
rt/summarize.sh direct,main,cand13h calls musl arithmetic | tee $RW/results/runtime-m16.tsv
scripts/sweep.sh m16 12 revert main cand12 cand13h
echo m16-done
