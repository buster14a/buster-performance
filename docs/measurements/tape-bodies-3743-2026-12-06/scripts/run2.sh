#!/bin/bash
# run2.sh BASE STUDY TAG [RUNS] [ROUNDS]: sqlite3.c and the RAD Debugger's five units by the tape path on one thread
# (CPU 3): the study's event traces first, then BASE and STUDY with BUSTER_STUDY unset and in the study's modes, as
# whole processes. Each configuration takes the 9700X's lock for its own runs (three warm compiles, then
# perf stat -r RUNS), and writes the busiest processes and the load before and after them, inside the hold.
set -u
BASE=$1; STUDY=$2; tag=$3; runs=${4:-20}; rounds=${5:-2}
D=/dev/shm/3743-claude-bodies
L=$HOME/buster-fast-bench/3743-claude-bodies/logs
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
KIT=$D/radkit/raddebugger-tape-5b0d5f6
O=$D/o/$tag; T=$L/traces-$tag; mkdir -p $O $T
lock() { EXCLUSIVE_OWNER=claude-bodies-3743 EXCLUSIVE_TITLE='tape path: function bodies on more than one thread (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 300 "$@"; }
export -f lock
one() { # one LABEL MODE COMPILER DIR ARGS...
    local label=$1 mode=$2 C=$3 dir=$4; shift 4
    ( cd $dir && lock bash -c '
      label=$1; mode=$2; C=$3; runs=$4; O=$5; shift 5
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      if [ "$mode" != off ]; then export BUSTER_STUDY=$mode; fi
      rm -f $O/a.o
      for i in 1 2 3; do taskset -c 3 $C "$@" -o $O/a.o; st=$?; done
      sha=none; [ -f $O/a.o ] && sha=$(sha256sum < $O/a.o | cut -c1-12)
      taskset -c 3 perf stat -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock,page-faults,context-switches -r $runs $C "$@" -o $O/a.o 2>&1 | awk -v l="$label" -v s="$sha" -v st="$st" "/cycles:u/{cu=\$1} /cycles:k/{ck=\$1} /instructions:u/{iu=\$1} /branch-misses/{bm=\$1} /task-clock/{tc=\$1} /page-faults/{pf=\$1} /context-switches/{cs=\$1} /elapsed/{el=\$1; pm=\$3} END{printf \"%-40s wall %8.3f ms (+-%s) task %7.2f ms  user %s  kernel %s  instr %s  miss %s  faults %s  cs %s  status %s obj %s\n\", l, el*1000, pm, tc, cu, ck, iu, bm, pf, cs, st, s}"
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      ' _ "$label" "$mode" "$C" "$runs" "$O" "$@" )
}
trace() { # trace NAME MODE EVENT REPS DIR ARGS...
    local name=$1 mode=$2 event=$3 reps=$4 dir=$5; shift 5
    ( cd $dir && lock bash -c '
      name=$1; mode=$2; event=$3; reps=$4; C=$5; O=$6; T=$7; shift 7
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      export BUSTER_STUDY=$mode BUSTER_STUDY_EVENT=$event
      for i in 1 2 3; do taskset -c 3 $C "$@" -o $O/a.o; done
      for i in $(seq $reps); do BUSTER_STUDY_OUT=$T/$name.${mode//:/-}.$event.$i.bin taskset -c 3 $C "$@" -o $O/a.o; done
      echo "trace $name $mode $event x$reps: $(ls $T/$name.${mode//:/-}.$event.*.bin | wc -l) files, $(stat -c %s $T/$name.${mode//:/-}.$event.1.bin) bytes"
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      ' _ "$name" "$mode" "$event" "$reps" "$STUDY" "$O" "$T" "$@" )
}
echo "== $(date -u +%FT%TZ) base $BASE study $STUDY runs $runs rounds $rounds"; cat /proc/loadavg; uname -r
cat /sys/devices/system/cpu/smt/active /sys/devices/system/cpu/cpu3/topology/thread_siblings_list
sha256sum $BASE $STUDY | cut -c1-16
sq=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
cd $KIT/raddebugger/build && source ../../options.sh
unit() { # unit NAME: its directory in `dir` and its arguments in `args`
    if [ "$1" = sqlite3 ]; then dir=$SQ; args=("${sq[@]}"); else dir=$KIT/raddebugger/build; args=("${rad_flags[@]}" ../src/$1.c); fi
}
units=(sqlite3 "${rad_units[@]}")
for u in "${units[@]}"; do
  unit $u; n=$(basename $u)
  trace $n marks cycles 7 $dir "${args[@]}"
  trace $n marks instructions 3 $dir "${args[@]}"
  trace $n skip cycles 5 $dir "${args[@]}"
  trace $n defer:1 cycles 5 $dir "${args[@]}"
  trace $n defer:0 cycles 5 $dir "${args[@]}"
  trace $n deferkeyed:0 cycles 5 $dir "${args[@]}"
  trace $n deferkeyed:0:x:1 cycles 5 $dir "${args[@]}"
done
echo "== $(date -u +%FT%TZ) traces done"
sqlite_modes=(marks skip skipscalar own:0:2 own:1:2 defer:1 defer:16 defer:256 defer:0 deferkeyed:1 deferkeyed:0 deferkeyed:0:r deferkeyed:0:x:1)
rad_modes=(skip defer:1 defer:0 deferkeyed:0 deferkeyed:0:x:1)
for round in $(seq $rounds); do
  for u in "${units[@]}"; do
    unit $u; n=$(basename $u)
    if [ $u = sqlite3 ]; then modes=("${sqlite_modes[@]}"); else modes=("${rad_modes[@]}"); fi
    one "$n base" off $BASE $dir "${args[@]}"
    one "$n study off" off $STUDY $dir "${args[@]}"
    for m in "${modes[@]}"; do
      one "$n study $m" $m $STUDY $dir "${args[@]}"
    done
  done
  echo "== $(date -u +%FT%TZ) round $round done"
done
rm -rf $O
echo "== $(date -u +%FT%TZ) done"; cat /proc/loadavg
