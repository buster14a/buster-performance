#!/bin/bash
# m22.sh: the change with the scan's lists placed for the pages a compile writes first (final5: names after the window's
# blocks, a long window's marks and closers at fixed places, a census's lists after the closers; m21 showed final3's
# places, moving with each window's length, cost sqlite3.c 65 faults a compile) at main c968022b: sqlite3.c's compile by
# revert2, main2, final, final3 and final5, 16 rounds; its programs (they must be final's, byte for byte); G1's compile
# by direct, revert2, main2, final3 and final5.
set -uo pipefail
H=$HOME/buster-fast-bench/3743-claude-homes-cost
cd $H
C=c968022b1055986c780f41901832b231c9de2283
scripts/tree.sh final5 $C patches/final5.patch || exit 1
scripts/sweep.sh m22 16 revert2 main2 final final3 final5
RW=/tmp/3743-claude-homes-cost-rt
grep -q "^final5	" $RW/configs.tsv || printf 'final5\tfinal5\t-\n' >> $RW/configs.tsv
rt/objects.sh final5
(cd $RW/bin && sha256sum lua-final lua-final5 speedtest1-final speedtest1-final5 bench-final bench-final5) | tee $RW/results/programs-final5.sha256
cp -r $RW/results/compile $RW/results/compile-m21
for corpus in sqlite lua empty; do rt/compile.sh $corpus 11 direct revert2 main2 final3 final5; done
rt/compile.sh musl 5 direct revert2 main2 final3 final5
echo m22-done
