#!/bin/bash
# final1.sh BASE HEAD [RUNS]: sqlite3.c and the RAD Debugger's five units by the tape path: BASE and HEAD on one
# thread (CPU 3) in turn, then HEAD piped on core 3's two threads (CPUs 3 and 11), on cores 3 and 4, and on
# CPUs 3-7 and their siblings. Whole processes; each configuration under the 9700X's lock for its own runs.
set -u
BASE=$1; HEAD=$2; runs=${3:-30}
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
KIT=/dev/shm/3743-claude-fable/radkit/raddebugger-tape-5b0d5f6
O=/dev/shm/3743-claude-fable/final-o; mkdir -p $O
lock() { EXCLUSIVE_OWNER=claude-fable-3743 EXCLUSIVE_TITLE='tape path single-core throughput redesign' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 300 "$@"; }
export -f lock
one() { # one LABEL CPUS COMPILER DIR ARGS...
    local label=$1 cpus=$2 C=$3 dir=$4; shift 4
    ( cd $dir && lock bash -c '
      label=$1; cpus=$2; C=$3; runs=$4; O=$5; shift 5
      for i in 1 2 3; do taskset -c $cpus $C "$@" -o $O/a.o; done
      sha=$(sha256sum < $O/a.o | cut -c1-12); producer=$(readelf -p .comment $O/a.o | grep -o "buster tape" | head -1)
      taskset -c $cpus perf stat -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock,page-faults,context-switches -r $runs $C "$@" -o $O/a.o 2>&1 | awk -v l="$label" -v s="$sha" -v p="$producer" "/cycles:u/{cu=\$1} /cycles:k/{ck=\$1} /instructions:u/{iu=\$1} /branch-misses/{bm=\$1} /task-clock/{tc=\$1} /page-faults/{pf=\$1} /context-switches/{cs=\$1} /elapsed/{el=\$1; pm=\$3} END{printf \"%-44s wall %8.3f ms (+-%s) task %7.2f ms  user %s  kernel %s  instr %s  miss %s  faults %s  cs %s  obj %s %s\n\", l, el*1000, pm, tc, cu, ck, iu, bm, pf, cs, s, p}"
      ' _ "$label" "$cpus" "$C" "$runs" "$O" "$@" )
}
echo "== $(date -u +%FT%TZ) base $BASE head $HEAD runs $runs"; cat /proc/loadavg; uname -r; cat /sys/devices/system/cpu/smt/active /sys/devices/system/cpu/cpu3/topology/thread_siblings_list
sq=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
for round in 1 2 3; do
  one "sqlite3.c base one thread (3)"      3    $BASE $SQ --tape "${sq[@]}"
  one "sqlite3.c head one thread (3)"      3    $HEAD $SQ --tape "${sq[@]}"
  one "sqlite3.c head piped, one CPU (3)"  3    $HEAD $SQ --tape-pipe "${sq[@]}"
  one "sqlite3.c head piped (3,11)"        3,11 $HEAD $SQ --tape-pipe "${sq[@]}"
  one "sqlite3.c head piped (3,4)"         3,4  $HEAD $SQ --tape-pipe "${sq[@]}"
  one "sqlite3.c head piped (3-7,11-15)"   3-7,11-15 $HEAD $SQ --tape-pipe "${sq[@]}"
done
cd $KIT/raddebugger/build && source ../../options.sh
half=$(( runs / 2 ))
for round in 1 2; do
  for u in "${rad_units[@]}"; do
    n=$(basename $u)
    one "$n base one thread (3)"     3    $BASE $KIT/raddebugger/build "${rad_flags[@]}" ../src/$u.c
    one "$n head one thread (3)"     3    $HEAD $KIT/raddebugger/build "${rad_flags[@]}" ../src/$u.c
    one "$n head piped (3,11)"       3,11 $HEAD $KIT/raddebugger/build "${rad_flags[@]}" --tape-pipe ../src/$u.c
    one "$n head piped (3,4)"        3,4  $HEAD $KIT/raddebugger/build "${rad_flags[@]}" --tape-pipe ../src/$u.c
  done
done
rm -rf $O
cat /proc/loadavg
