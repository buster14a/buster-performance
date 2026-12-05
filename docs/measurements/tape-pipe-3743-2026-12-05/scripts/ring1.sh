#!/bin/bash
# ring1.sh COMPILER: the pipe's ring sizes on core 3's two threads, each configuration under the lock.
set -u
C=$1; runs=${2:-30}
cd /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
opts="-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c"
lock() { EXCLUSIVE_OWNER=claude-fable-3743 EXCLUSIVE_TITLE='tape path single-core throughput redesign' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 "$@"; }
one() { local label=$1 cpus=$2 mode=$3; shift 3
    lock env "$@" bash -c "
      for i in 1 2 3; do taskset -c $cpus $C $mode $opts -o /dev/shm/fable-p.o; done
      for round in 1 2; do
        taskset -c $cpus perf stat -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock,page-faults,context-switches -r $runs $C $mode $opts -o /dev/shm/fable-p.o 2>&1 | awk -v l=\"$label\" '/cycles:u/{cu=\$1} /cycles:k/{ck=\$1} /instructions:u/{iu=\$1} /branch-misses/{bm=\$1} /task-clock/{tc=\$1} /page-faults/{pf=\$1} /context-switches/{cs=\$1} /elapsed/{el=\$1; pm=\$3} END{printf \"%-28s wall %8.3f ms task %7.2f ms  user %s  kernel %s  instr %s  miss %s  faults %s  cs %s\n\", l, el*1000, tc, cu, ck, iu, bm, pf, cs}'
      done"
}
cat /proc/loadavg
one "one-thread cpu3" 3 --tape
for ring in 4 16; do for window in 16384 4096; do
  one "core3 ring $ring window $window" 3,11 --tape-pipe BUSTER_TAPE_PIPE_RING=$ring BUSTER_TAPE_PIPE_WINDOW=$window
done; done
one "3+4 ring 16 window 16384" 3,4 --tape-pipe BUSTER_TAPE_PIPE_RING=16
lock env BUSTER_TAPE_PIPE_STATS=1 BUSTER_TAPE_PIPE_RING=16 taskset -c 3,11 $C --tape-pipe $opts -o /dev/shm/fable-p.o
lock env BUSTER_TAPE_PIPE_STATS=1 BUSTER_TAPE_PIPE_RING=16 BUSTER_TAPE_PIPE_WINDOW=4096 taskset -c 3,11 $C --tape-pipe $opts -o /dev/shm/fable-p.o
rm -f /dev/shm/fable-p.o
