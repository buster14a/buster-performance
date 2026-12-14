#!/bin/bash
# wait1.sh COMPILER [RUNS]: the pipe's wait policies on sqlite3.c; each configuration under the lock for its own runs.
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
        taskset -c $cpus perf stat -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock,page-faults,context-switches -r $runs $C $mode $opts -o /dev/shm/fable-p.o 2>&1 | awk -v l=\"$label\" -v s=\$sha '/cycles:u/{cu=\$1} /cycles:k/{ck=\$1} /instructions:u/{iu=\$1} /branch-misses/{bm=\$1} /task-clock/{tc=\$1} /page-faults/{pf=\$1} /context-switches/{cs=\$1} /elapsed/{el=\$1; pm=\$3} END{printf \"%-30s wall %8.3f ms (+-%s) task %7.2f ms  user %s  kernel %s  instr %s  faults %s  cs %s  obj %s\n\", l, el*1000, pm, tc, cu, ck, iu, pf, cs, s}'
      done"
}
echo "== $(date -u +%FT%TZ) $C"; cat /proc/loadavg
one "one-thread cpu3"            3     --tape
for cpus in 3,11 3,4 3-7,11-15; do
  one "$cpus first-spin wait 1ms"   $cpus --tape-pipe BUSTER_TAPE_PIPE_FIRST_SPIN=1
  one "$cpus wait 1ms"              $cpus --tape-pipe
  one "$cpus wait 100us"            $cpus --tape-pipe BUSTER_TAPE_PIPE_WAIT=380000
  one "$cpus wait 20us"             $cpus --tape-pipe BUSTER_TAPE_PIPE_WAIT=76000
  one "$cpus futex only"            $cpus --tape-pipe BUSTER_TAPE_PIPE_WAIT=0
done
one "one-thread cpu3"            3     --tape
rm -f /dev/shm/fable-p.o
cat /proc/loadavg
