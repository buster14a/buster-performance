#!/bin/bash
# parent.sh again with g2's exact command (measure.sh: from $D/work, with the compile's own -o $D/work/sqlite/TREE.o
# before measure-compile's), the trees in turn, twice, each one run under the lock.
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4255
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd "$D/work"
for i in 1 2; do
    for tree in base branch; do
        $X taskset -c 3 "$D/parent-one.sh" "$D/$tree/build/compiler" "$D/results/parent2-$tree-$i.txt" -c -DSQLITE_OMIT_LOAD_EXTENSION \
            -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o "$D/work/sqlite/$tree.o" \
            2> "$D/results/parent2-$tree-$i.err"
        echo "parent2 $tree $i $?"
    done
done
echo parent2-done
