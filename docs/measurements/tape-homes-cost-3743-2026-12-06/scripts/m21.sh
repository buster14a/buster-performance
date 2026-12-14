#!/bin/bash
# m21.sh: the change with a scan's lists in one span (final3: m20's G1 compile showed final's seven spans cost a small
# unit page faults) at main c968022b: sqlite3.c's compile by revert2, main2, final and final3, 16 rounds; its programs
# (they must be final's, byte for byte); G1's compile by direct, revert2, main2, final and final3.
set -uo pipefail
H=$HOME/buster-fast-bench/3743-claude-homes-cost
cd $H
C=c968022b1055986c780f41901832b231c9de2283
scripts/tree.sh final3 $C patches/final3.patch || exit 1
scripts/sweep.sh m21 16 revert2 main2 final final3
RW=/tmp/3743-claude-homes-cost-rt
grep -q "^final3	" $RW/configs.tsv || printf 'final3\tfinal3\t-\n' >> $RW/configs.tsv
rt/objects.sh final3
(cd $RW/bin && sha256sum lua-final lua-final3 speedtest1-final speedtest1-final3 bench-final bench-final3) | tee $RW/results/programs-final3.sha256
for corpus in sqlite lua empty; do rt/compile.sh $corpus 11 direct revert2 main2 final final3; done
rt/compile.sh musl 5 direct revert2 main2 final final3
echo m21-done
