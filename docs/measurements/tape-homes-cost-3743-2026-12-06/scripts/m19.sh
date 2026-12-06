#!/bin/bash
# m19.sh: the change at main c968022b (tree final: main2 with final2.patch) against that main (main2) and against it
# without #4200's homes (revert2), with the trees the candidates were measured at (be14f9c5: revert, main, cand11):
# sqlite3.c's compile in one hold, 16 rounds; then tape-homes-3820-2026-12-05's harness: the programs' objects and
# outputs, 21 rounds of each of the seven programs by direct (c84011a1's programs), main2 and final; and G1's compile
# (sqlite3.c, Lua's units, an empty unit 500 times: 11 rounds; musl's units: 5) by direct, revert2, main2 and final.
set -uo pipefail
H=$HOME/buster-fast-bench/3743-claude-homes-cost
cd $H
C=c968022b1055986c780f41901832b231c9de2283
scripts/tree.sh main2 $C || exit 1
scripts/tree.sh final $C patches/final2.patch || exit 1
R2=revert2
scripts/tree.sh revert2 $C patches/revert2.patch || R2=
scripts/sweep.sh m19 16 revert main cand11 $R2 main2 final
RW=/tmp/3743-claude-homes-cost-rt
[ -d $RW/results/runtime-m17 ] || { cp -a $RW/results/runtime $RW/results/runtime-m17; cp -a $RW/results/quality $RW/results/quality-m17; }
rt/setup.sh || exit 1
for c in main2 final $R2; do grep -q "^$c	" $RW/configs.tsv || printf '%s\t%s\t-\n' $c $c >> $RW/configs.tsv; done
rt/objects.sh main2 final
for p in calls arithmetic musl closures strings tables speedtest1; do rt/run.sh $p 21 direct main2 final; done
rt/summarize.sh direct,main2,final calls arithmetic musl closures strings tables speedtest1 | tee $RW/results/runtime-m19.tsv
for corpus in sqlite lua empty; do rt/compile.sh $corpus 11 direct $R2 main2 final; done
rt/compile.sh musl 5 direct $R2 main2 final
echo m19-done
