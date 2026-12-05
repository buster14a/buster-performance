#!/bin/bash
# trace1.sh COMPILER CPUS: one piped compile of sqlite3.c with the pipe's trace, under the lock.
set -u
C=$1; cpus=$2
cd /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
opts="-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c"
lock() { EXCLUSIVE_OWNER=claude-fable-3743 EXCLUSIVE_TITLE='tape path single-core throughput redesign' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 "$@"; }
lock bash -c "for i in 1 2 3; do taskset -c $cpus $C --tape-pipe $opts -o /dev/shm/fable-p.o; done; BUSTER_TAPE_PIPE_TRACE=1 BUSTER_TAPE_PIPE_STATS=1 taskset -c $cpus $C --tape-pipe $opts -o /dev/shm/fable-p.o"
rm -f /dev/shm/fable-p.o
