#!/bin/bash
# Where the plain -c of sqlite3.c's peak (wait4: 39,432 KiB at the base, 45,172 at the branch; at exit_group both hold
# ~21.5 MB, smaps.sh) goes: each tree's compile under gdb, stopped at every munmap and madvise (entry and return) and at
# exit_group, printing the call's arguments with VmRSS and VmHWM. Each a run under the lock.
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4255
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
until grep -q '^g1c-done' "$D/g1c.log"; do sleep 10; done
cd "$D/work/sqlite"
for tree in base branch; do
  $X taskset -c 2 timeout -k 10 300 gdb -batch -nx -x "$D/peak.gdb" --args "$D/$tree/build/compiler" -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
    -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o "$D/work/sqlite/$tree.o" > "$D/results/peak-$tree.txt" 2>&1
  echo "peak $tree $?"
done
echo peak-done
