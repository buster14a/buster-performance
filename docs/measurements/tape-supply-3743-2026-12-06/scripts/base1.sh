#!/bin/bash
# base1.sh COMPILER TAG [RUNS]: the tape path's whole compiles on one hardware thread (CPU 3): sqlite3.c and the RAD
# Debugger's five units as whole processes (perf stat -r RUNS), then sqlite3.c's profiles by function: cycles,
# instructions and mispredicted branches, each sampled under the 9700X's 63,300 samples a second. Each row takes the
# lock for its own runs (three warm compiles and an uncounted row inside the hold) and writes the busiest processes and
# the load before and after them.
set -u
C=$1; tag=$2; runs=${3:-10}
D=/dev/shm/3743-claude-next
L=$HOME/buster-fast-bench/3743-claude-next/logs
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
KIT=$D/radkit/raddebugger-tape-5b0d5f6
O=$D/o/$tag; P=$L/prof-$tag; mkdir -p $O $P
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 300 "$@"; }
export -f lock
one() { # one LABEL CPUS DIR ARGS...
    local label=$1 cpus=$2 dir=$3; shift 3
    ( cd $dir && lock bash -c '
      label=$1; cpus=$2; C=$3; runs=$4; O=$5; shift 5
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      rm -f $O/a.o $O/bails.txt
      for i in 1 2 3; do BUSTER_TEST_TAPE_BAILS=$O/bails.txt taskset -c $cpus $C "$@" -o $O/a.o; st=$?; done
      sha=none; [ -f $O/a.o ] && sha=$(sha256sum < $O/a.o | cut -c1-12)
      comment=$(readelf -p .comment $O/a.o 2>/dev/null | grep -o "buster[a-z -]*" | head -1); bails=$(cat $O/bails.txt 2>/dev/null | head -c 120)
      taskset -c $cpus perf stat -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock,page-faults,context-switches -r 3 $C "$@" -o $O/a.o > /dev/null 2>&1
      taskset -c $cpus perf stat -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock,page-faults,context-switches -r $runs $C "$@" -o $O/a.o 2>&1 | awk -v l="$label" -v s="$sha" -v st="$st" -v cm="$comment" -v b="$bails" "/cycles:u/{cu=\$1} /cycles:k/{ck=\$1} /instructions:u/{iu=\$1} /branch-misses/{bm=\$1} /task-clock/{tc=\$1} /page-faults/{pf=\$1} /context-switches/{cs=\$1} /elapsed/{el=\$1; pm=\$3} END{printf \"%-34s wall %8.3f ms (+-%s) task %7.2f ms  user %s  kernel %s  instr %s  miss %s  faults %s  cs %s  status %s obj %s [%s] bails [%s]\n\", l, el*1000, pm, tc, cu, ck, iu, bm, pf, cs, st, s, cm, b}"
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      ' _ "$label" "$cpus" "$C" "$runs" "$O" "$@" )
}
prof() { # prof NAME EVENT PERIOD REPS DIR ARGS...
    local name=$1 event=$2 period=$3 reps=$4 dir=$5; shift 5
    ( cd $dir && lock bash -c '
      name=$1; event=$2; period=$3; reps=$4; C=$5; O=$6; P=$7; shift 7
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      for i in 1 2 3; do taskset -c 3 $C "$@" -o $O/a.o; done
      export C O reps
      taskset -c 3 perf record -q -e $event:u -c $period -o $O/$name.$event.data -- bash -c "for i in \$(seq \$reps); do \$C \"\$@\" -o \$O/a.o; done" _ "$@" 2>&1 | tail -2
      perf report -i $O/$name.$event.data --stdio --sort sym -n 2>/dev/null | grep -v "^#" | grep -v "^$" > $P/$name.$event.txt
      perf script -i $O/$name.$event.data -F pid,time,ip,sym 2>/dev/null | xz -6 > $P/$name.$event.script.xz
      echo "prof $name $event -c $period x$reps: $(grep -c . $P/$name.$event.txt) symbols, $(xz -dc $P/$name.$event.script.xz | wc -l) samples"
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      rm -f $O/$name.$event.data
      ' _ "$name" "$event" "$period" "$reps" "$C" "$O" "$P" "$@" )
}
echo "== $(date -u +%FT%TZ) compiler $C runs $runs"; cat /proc/loadavg; uname -r
cat /sys/devices/system/cpu/smt/active /sys/devices/system/cpu/cpu3/topology/thread_siblings_list
sha256sum $C | cut -c1-16
sq=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
cd $KIT/raddebugger/build && source ../../options.sh
unit() { if [ "$1" = sqlite3 ]; then dir=$SQ; args=("${sq[@]}"); else dir=$KIT/raddebugger/build; args=("${rad_flags[@]}" ../src/$1.c); fi; }
units=(sqlite3 "${rad_units[@]}")
for round in 1 2; do
  for u in "${units[@]}"; do unit $u; one "$(basename $u) 1t" 3 $dir "${args[@]}"; done
done
unit sqlite3
prof sqlite3 cycles 100003 60 $dir "${args[@]}"
prof sqlite3 instructions 250007 60 $dir "${args[@]}"
prof sqlite3 branch-misses 1009 60 $dir "${args[@]}"
unit raddbg/raddbg_main
prof raddbg_main cycles 100003 60 $dir "${args[@]}"
prof raddbg_main branch-misses 1009 60 $dir "${args[@]}"
rm -rf $O
echo "== $(date -u +%FT%TZ) done"; cat /proc/loadavg
