#!/bin/bash
# peak.sh again with each call's RssAnon and RssFile beside VmRSS and VmHWM (peak2.gdb), the trees in turn, twice: at
# the first madvise, before the compile reads its input, the branch's process held 4,636 KB against the base's 1,000.
# Each compile a run under the lock.
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4255
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd "$D/work/sqlite"
for round in 1 2; do
  for tree in base branch; do
    $X taskset -c 2 timeout -k 10 300 gdb -batch -nx -x "$D/peak2.gdb" --args "$D/$tree/build/compiler" -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o "$D/work/sqlite/$tree.o" > "$D/results/peak2-$tree-$round.txt" 2>&1
    echo "peak2 $tree $round $?"
  done
done
echo peak2-done
