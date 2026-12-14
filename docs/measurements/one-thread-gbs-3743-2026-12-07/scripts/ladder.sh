#!/bin/bash
# The byte-class ladder's inputs (one hold), then one hold of counters an input.
D=~/buster-fast-bench/3743-opencode-gbs
cd $D
export EXCLUSIVE_OWNER=opencode-fable-3743-research EXCLUSIVE_TITLE="one-thread GB/s research on main 86ddcaf3b" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
X=~/buster-fast-bench/exclusive.sh
S=$D/corpus/sqlite; O=/dev/shm/opencode-gbs/o; L=/dev/shm/opencode-gbs/ladder
mkdir -p $O/ladder $L results
t=$'\t'
$X bash -c "$D/buster/build/compiler -E -P -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$S $S/sqlite3.c -o $L/pre.c && python3 gen.py $S/sqlite3.c $L/pre.c $L" > results/ladder-gen.txt 2>&1
for f in comments skipped preprocessed declarations repeat-median repeat-large table; do
    echo "$O/ladder${t}-c${t}-w${t}$L/$f.c${t}-o${t}$O/ladder/$f.o" > lists/ladder-$f.list
    $X ./stat.sh ladder-$f 20 bails > results/stat-ladder-$f.txt 2>&1
done
echo LADDER-DONE > results/ladder.done
