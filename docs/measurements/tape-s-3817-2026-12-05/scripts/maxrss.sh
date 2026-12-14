#!/bin/bash
# The plain -c of sqlite3.c's own peak at each tree (maxrss.c: each spawned by a small process, the trees in turn, ten
# rounds), against measure-compile's wait4 peak (39,432 KiB at the base, 45,172 at the branch), which counts the
# measuring process too. The build of maxrss and the run, each under the lock.
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4255
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
$X cc -O2 -Wall -Werror -o "$D/maxrss" "$D/maxrss.c"
echo "maxrss-build $?"
cd "$D/work/sqlite"
$X taskset -c 2 "$D/maxrss" 10 "$D/base/build/compiler" "$D/branch/build/compiler" -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
  -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o "$D/work/sqlite/maxrss.o" > "$D/results/maxrss.txt" 2> "$D/results/maxrss.err"
echo "maxrss $?"
echo maxrss-done
