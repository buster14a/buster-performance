#!/bin/bash
# run4.sh BASE STUDY TAG [RUNS]: sqlite3.c and the RAD Debugger's five units by the tape path: the study's event
# traces on one thread (CPU 3), whole-process timings of BASE and of STUDY's modes, and pairs of compiles at once on
# one core's two threads (CPUs 3 and 11) and on two cores (CPUs 3 and 4). The 9700X's queue was 17 deep when this
# was written, so the order is by what the study needs first. Each configuration takes the 9700X's lock for its own runs (three warm compiles, then
# perf stat -r RUNS), and writes the busiest processes and the load before and after them, inside the hold.
set -u
BASE=$1; STUDY=$2; tag=$3; runs=${4:-20}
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
pair() { # pair LABEL CPUA CPUB MODEA MODEB COMPILER PIPED DIR ARGS...: two compiles at once, each -r RUNS; PIPED: one --tape-pipe compile on both CPUs
    local label=$1 a=$2 b=$3 ma=$4 mb=$5 C=$6 piped=$7 dir=$8; shift 8
    ( cd $dir && lock bash -c '
      label=$1; a=$2; b=$3; ma=$4; mb=$5; C=$6; piped=$7; runs=$8; O=$9; shift 9
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      row() { awk -v l="$1" "/cycles:u/{cu=\$1} /cycles:k/{ck=\$1} /instructions:u/{iu=\$1} /task-clock/{tc=\$1} /context-switches/{cs=\$1} /elapsed/{el=\$1; pm=\$3} END{printf \"%-52s wall %8.3f ms (+-%s) task %7.2f ms  user %s  kernel %s  instr %s  cs %s\n\", l, el*1000, pm, tc, cu, ck, iu, cs}"; }
      ev=cycles:u,cycles:k,instructions:u,task-clock,context-switches
      if [ "$piped" = piped ]; then
        for i in 1 2 3; do taskset -c $a,$b $C "$@" --tape-pipe -o $O/a.o; done
        taskset -c $a,$b perf stat -e $ev -r $runs $C "$@" --tape-pipe -o $O/a.o 2>&1 | row "$label"
      else
        for i in 1 2 3; do BUSTER_STUDY=$ma taskset -c $a $C "$@" -o $O/a.o; BUSTER_STUDY=$mb taskset -c $b $C "$@" -o $O/b.o; done
        ( BUSTER_STUDY=$ma taskset -c $a perf stat -e $ev -r $runs $C "$@" -o $O/a.o 2>&1 | row "$label: $ma on $a" ) &
        ( BUSTER_STUDY=$mb taskset -c $b perf stat -e $ev -r $runs $C "$@" -o $O/b.o 2>&1 | row "$label: $mb on $b" ) &
        wait
      fi
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      ' _ "$label" "$a" "$b" "$ma" "$mb" "$C" "$piped" "$runs" "$O" "$@" )
}
pairtrace() { # pairtrace NAME CPUA CPUB MODE REPS DIR ARGS...: the mode's traces on CPUA while the same compile loops on CPUB
    local name=$1 a=$2 b=$3 mode=$4 reps=$5 dir=$6; shift 6
    ( cd $dir && lock bash -c '
      name=$1; a=$2; b=$3; mode=$4; reps=$5; C=$6; O=$7; T=$8; shift 8
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      export BUSTER_STUDY=$mode BUSTER_STUDY_EVENT=cycles
      for i in 1 2 3; do taskset -c $a $C "$@" -o $O/a.o; done
      ( for i in $(seq $((reps * 3))); do taskset -c $b $C "$@" -o $O/b.o; done ) &
      for i in $(seq $reps); do BUSTER_STUDY_OUT=$T/$name.${mode//:/-}.beside$b.$i.bin taskset -c $a $C "$@" -o $O/a.o; done
      wait
      echo "pairtrace $name $mode on $a beside $b x$reps: $(ls $T/$name.${mode//:/-}.beside$b.*.bin | wc -l) files"
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      ' _ "$name" "$a" "$b" "$mode" "$reps" "$STUDY" "$O" "$T" "$@" )
}
echo "== $(date -u +%FT%TZ) base $BASE study $STUDY runs $runs"; cat /proc/loadavg; uname -r
cat /sys/devices/system/cpu/smt/active /sys/devices/system/cpu/cpu3/topology/thread_siblings_list
sha256sum $BASE $STUDY | cut -c1-16
sq=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
cd $KIT/raddebugger/build && source ../../options.sh
unit() { # unit NAME: its directory in `dir` and its arguments in `args`
    if [ "$1" = sqlite3 ]; then dir=$SQ; args=("${sq[@]}"); else dir=$KIT/raddebugger/build; args=("${rad_flags[@]}" ../src/$1.c); fi
}
stage() { echo "== $(date -u +%FT%TZ) stage $1"; }
unit sqlite3
stage 1
trace sqlite3 deferkeyed:0:x:1 cycles 5 $dir "${args[@]}"
trace sqlite3 skip cycles 5 $dir "${args[@]}"
stage 2
unit raddbg/raddbg_main
trace raddbg_main marks cycles 7 $dir "${args[@]}"
trace raddbg_main deferkeyed:0:x:1 cycles 5 $dir "${args[@]}"
trace raddbg_main skip cycles 5 $dir "${args[@]}"
stage 3
unit sqlite3
pair "sqlite3 piped (3,11)" 3 11 off off $BASE piped $dir "${args[@]}"
pair "sqlite3 piped (3,4)" 3 4 off off $BASE piped $dir "${args[@]}"
pair "sqlite3 two at once (3,11)" 3 11 off off $STUDY apart $dir "${args[@]}"
pair "sqlite3 halves (3,11)" 3 11 own:0:2 own:1:2 $STUDY apart $dir "${args[@]}"
pair "sqlite3 halves (3,4)" 3 4 own:0:2 own:1:2 $STUDY apart $dir "${args[@]}"
stage 4
one "sqlite3 base" off $BASE $dir "${args[@]}"
one "sqlite3 study off" off $STUDY $dir "${args[@]}"
for m in skip defer:1 defer:0 deferkeyed:0:x:1; do one "sqlite3 study $m" $m $STUDY $dir "${args[@]}"; done
stage 5
for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk; do
  unit $u; n=$(basename $u)
  trace $n marks cycles 7 $dir "${args[@]}"
  trace $n deferkeyed:0:x:1 cycles 5 $dir "${args[@]}"
  trace $n skip cycles 5 $dir "${args[@]}"
done
stage 6
unit sqlite3
trace sqlite3 defer:0 cycles 5 $dir "${args[@]}"
trace sqlite3 deferkeyed:0 cycles 5 $dir "${args[@]}"
trace sqlite3 defer:1 cycles 5 $dir "${args[@]}"
pairtrace sqlite3 3 11 marks 7 $dir "${args[@]}"
pair "sqlite3 two at once (3,4)" 3 4 off off $STUDY apart $dir "${args[@]}"
stage 7
one "sqlite3 base (again)" off $BASE $dir "${args[@]}"
one "sqlite3 study off (again)" off $STUDY $dir "${args[@]}"
for m in skip skipscalar defer:1 defer:16 defer:256 defer:0 deferkeyed:0 deferkeyed:0:x:1; do one "sqlite3 study $m (again)" $m $STUDY $dir "${args[@]}"; done
stage 8
unit raddbg/raddbg_main
one "raddbg_main base" off $BASE $dir "${args[@]}"
one "raddbg_main study off" off $STUDY $dir "${args[@]}"
for m in skip defer:1 defer:0 deferkeyed:0:x:1; do one "raddbg_main study $m" $m $STUDY $dir "${args[@]}"; done
pair "raddbg_main piped (3,11)" 3 11 off off $BASE piped $dir "${args[@]}"
pair "raddbg_main piped (3,4)" 3 4 off off $BASE piped $dir "${args[@]}"
rm -rf $O
echo "== $(date -u +%FT%TZ) done"; cat /proc/loadavg
