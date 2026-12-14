#!/bin/bash
# Where -S's time goes on the tape path: perf record of the branch's -S of sqlite3.c on CPU 2, one run under the lock,
# and the report by symbol.
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3817
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd "$D/work/sqlite"
# Twenty compiles in one record, under the host's 63,300 samples a second.
~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -o "$D/results/s.perf" -F 49999 -- bash -c 'for i in $(seq 20); do "$0" -S -DSQLITE_OMIT_LOAD_EXTENSION \
  -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$1" "$1/sqlite3.c" -o "$2" || exit 1; done' "$D/branch/build/compiler" "$sqlite" "$D/work/sqlite/profiled.s"
echo "perf $?"
perf report -q -i "$D/results/s.perf" --sort dso,symbol --percent-limit 0.3 --stdio 2> /dev/null | head -60 > "$D/results/profile-sqlite-S.txt"
echo done
