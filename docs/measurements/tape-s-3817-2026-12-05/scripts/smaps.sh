#!/bin/bash
# Why the branch's plain -c of sqlite3.c peaks 5.6 MB higher than the base's (measure-compile's wait4 peak: 45,172 KiB
# against 39,432, the same minor faults): each tree's compile stopped at exit_group under gdb, its smaps then, each a
# run under the lock. Prints, for every mapping with resident pages, its range, Rss and AnonHugePages.
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4255
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
until grep -q '^g1b-done' "$D/g1b.log"; do sleep 10; done
cd "$D/work/sqlite"
for round in 1 2; do for tree in base branch; do
  $X taskset -c 2 gdb -batch -nx -ex 'catch syscall exit_group' -ex run \
    -ex 'python import gdb, re; pid = gdb.selected_inferior().pid; text = open("/proc/%d/smaps" % pid).read(); [print(block.split(chr(10))[0][:120], re.search(r"Rss: +(\d+)", block).group(1), re.search(r"AnonHugePages: +(\d+)", block).group(1)) for block in re.split(r"\n(?=[0-9a-f]+-[0-9a-f]+ )", text) if int(re.search(r"Rss: +(\d+)", block).group(1)) > 0]' \
    -ex kill --args "$D/$tree/build/compiler" -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 \
    -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o "$D/work/sqlite/$tree.o" > "$D/results/smaps-$tree-$round.txt" 2>&1
  echo "smaps $tree $round $?"
done; done
echo smaps-done
