#!/bin/bash
# Whose memory measure-compile's wait4 peak counts. Its child is a fork of the measuring process, then an exec, so the
# peak includes the measuring process's resident memory at the fork. An empty unit's compile peaks far lower than
# sqlite3.c's, so measure-compile of the empty unit shows that pre-exec memory of each tree's measure-compile; maxrss of
# the same compile shows the compile's own. The trees in turn, three times, each command one run under the lock.
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4255
X=~/buster-fast-bench/exclusive.sh
cd "$D/work/empty"
for i in 1 2 3; do
    for tree in base branch; do
        $X taskset -c 2 "$D/$tree/build/compiler" measure-compile --runs 3 -- -c "$D/work/empty/empty.c" \
            > "$D/results/mc-empty-$tree-$i.txt" 2> "$D/results/mc-empty-$tree-$i.err"
        echo "maxrss2 mc $tree $i $?"
    done
done
$X taskset -c 2 "$D/maxrss" 10 "$D/base/build/compiler" "$D/branch/build/compiler" -- -c "$D/work/empty/empty.c" \
    -o "$D/work/empty/maxrss.o" > "$D/results/maxrss-empty.txt" 2> "$D/results/maxrss-empty.err"
echo "maxrss2 own $?"
echo maxrss2-done
