#!/bin/bash
# pipe1.sh COMPILER [RUNS]: sqlite3.c by the tape path on one thread and piped, whole processes; each configuration
# under the 9700X's lock for its own runs.
set -u
C=$1; runs=${2:-30}
S=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd $S
opts="-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c"
lock() { EXCLUSIVE_OWNER=claude-fable-3743 EXCLUSIVE_TITLE='tape path single-core throughput redesign' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 "$@"; }
one() { # one LABEL CPUS MODE [ENV...]
    local label=$1 cpus=$2 mode=$3; shift 3
    lock env "$@" bash -c "
      for i in 1 2 3; do taskset -c $cpus $C $mode $opts -o /dev/shm/fable-p.o; done
      sha=\$(sha256sum < /dev/shm/fable-p.o | cut -c1-12)
      for round in 1 2; do
        taskset -c $cpus perf stat -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock,page-faults,context-switches -r $runs $C $mode $opts -o /dev/shm/fable-p.o 2>&1 | awk -v l=\"$label\" -v s=\$sha '/cycles:u/{cu=\$1} /cycles:k/{ck=\$1} /instructions:u/{iu=\$1} /branch-misses/{bm=\$1} /task-clock/{tc=\$1} /page-faults/{pf=\$1} /context-switches/{cs=\$1} /elapsed/{el=\$1; pm=\$3} END{printf \"%-28s wall %8.3f ms (+-%s) task %7.2f ms  user %s  kernel %s  instr %s  miss %s  faults %s  cs %s  obj %s\n\", l, el*1000, pm, tc, cu, ck, iu, bm, pf, cs, s}'
      done"
}
echo "== $(date -u +%FT%TZ) $C"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -4
one "one-thread cpu3"        3     --tape
one "pipe cpu3 only"         3     --tape-pipe
one "pipe core3 (3,11)"      3,11  --tape-pipe
one "pipe cores 3+4"         3,4   --tape-pipe
one "one-thread cpu3"        3     --tape
one "pipe core3 (3,11)"      3,11  --tape-pipe
if [ "${SWEEP:-0}" = 1 ]; then
  for ring in 2 4 8; do for window in 1024 2048 4096 8192 16384; do
    one "core3 ring $ring window $window" 3,11 --tape-pipe BUSTER_TAPE_PIPE_RING=$ring BUSTER_TAPE_PIPE_WINDOW=$window
  done; done
  for ring in 2 4; do for window in 2048 8192 16384; do
    one "3+4 ring $ring window $window" 3,4 --tape-pipe BUSTER_TAPE_PIPE_RING=$ring BUSTER_TAPE_PIPE_WINDOW=$window
  done; done
  lock env BUSTER_TAPE_PIPE_STATS=1 taskset -c 3,11 $C --tape-pipe $opts -o /dev/shm/fable-p.o
  lock env BUSTER_TAPE_PIPE_STATS=1 BUSTER_TAPE_PIPE_RING=2 BUSTER_TAPE_PIPE_WINDOW=4096 taskset -c 3,11 $C --tape-pipe $opts -o /dev/shm/fable-p.o
  lock env BUSTER_TAPE_PIPE_STATS=1 taskset -c 3,4 $C --tape-pipe $opts -o /dev/shm/fable-p.o
fi
rm -f /dev/shm/fable-p.o
cat /proc/loadavg
