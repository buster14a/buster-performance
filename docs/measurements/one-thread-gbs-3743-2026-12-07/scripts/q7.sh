#!/bin/bash
# sqlite3.c's prelude again with its headers named as the search finds them (q6's named them by absolute paths,
# which the copy and the shadow trees don't stand in for).
D=~/buster-fast-bench/3743-opencode-gbs
cd $D
export EXCLUSIVE_OWNER=opencode-fable-3743-research EXCLUSIVE_TITLE="one-thread GB/s research: header and start ceilings" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
X=~/buster-fast-bench/exclusive.sh
T=/dev/shm/opencode-gbs
while [ ! -f results/q6.done ]; do sleep 5; done
sed -i -e 's|"/usr/lib/clang/23/include/\([^"]*\)"|<\1>|' -e 's|"/usr/local/include/\([^"]*\)"|<\1>|' -e 's|"/usr/include/\([^"]*\)"|<\1>|' $T/prelude/sqlite/prelude.c
cat $T/prelude/sqlite/prelude.c > results/sqlite-prelude.c
for arm in copy shadow; do $X ./stat.sh sqlite-$arm 20 bails > results/stat-sqlite-$arm.txt 2>&1; done
for n in lua-copy lua-shadow muslw-copy muslw-shadow sqlite-copy sqlite-shadow rad-copy rad-shadow; do $X python3 tokens.py lists/$n.list $D/buster/build/compiler; done > results/tokens-shadow.txt 2>&1
echo Q7-DONE > results/q7.done
