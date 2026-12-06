#!/bin/bash
# m17.sh: m16's run-time half again (its inputs' directory on the host was gone): main's and cand13h's programs, their
# outputs, and the run time of Lua's calls, the musl workload and Lua's arithmetic against the direct path's build.
set -uo pipefail
H=$HOME/buster-fast-bench/3743-claude-homes-cost
cd $H
RW=/tmp/3743-claude-homes-cost-rt
rm -rf $RW/objects $RW/musl $RW/results/quality $RW/results/runtime
rt/setup.sh || exit 1
for c in main cand13h; do grep -q "^$c	" $RW/configs.tsv || printf '%s\t%s\t-\n' $c $c >> $RW/configs.tsv; done
rt/objects.sh main cand13h
cat $RW/results/check.direct.log
for p in calls musl arithmetic; do rt/run.sh $p 21 direct main cand13h; done
rt/summarize.sh direct,main,cand13h calls musl arithmetic | tee $RW/results/runtime-m17.tsv
echo m17-done
