#!/bin/bash
# #5598 base/head pair on the 9700X: sqlite3.c and Lua's lvm.c, wavefront -c, wf_bench --pair.
set -u
D=$HOME/buster-fast-bench/5598-claude/r2
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQ="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"
cd "$D" || exit 1
./base-wf-cc --version >/dev/null 2>&1; ./head-wf-cc -c -w -I$C/sqlite $SQ $C/sqlite/sqlite3.c -o /dev/shm/5598-h.o || exit 1
./base-wf-cc -c -w -I$C/sqlite $SQ $C/sqlite/sqlite3.c -o /dev/shm/5598-b.o || exit 1
cmp /dev/shm/5598-b.o /dev/shm/5598-h.o && echo "sqlite3.o identical"
sz=$(stat -c %s $C/sqlite/sqlite3.c)
./wf_bench --reps 21 --bytes $sz --raw sqlite.raw --pair -- base ./base-wf-cc -c -w -I$C/sqlite $SQ $C/sqlite/sqlite3.c -o /dev/shm/5598-a.o ::: head ./head-wf-cc -c -w -I$C/sqlite $SQ $C/sqlite/sqlite3.c -o /dev/shm/5598-c.o
echo "exit $?"
rm -f /dev/shm/5598-*.o
