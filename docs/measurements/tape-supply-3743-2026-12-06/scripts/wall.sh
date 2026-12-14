#!/bin/bash
# wall.sh TAG MODE ROUNDS RUNS UNIT VARIANT...: wall time of the layout variants, as lay.sh takes its counters (a round
# takes the variants in turn, each in a lock hold of its own: three unmeasured, then RUNS measured by perf stat).
# MODE: one (CPU 3), pipe1 (--tape-pipe on CPUs 3 and 11), pipe2 (--tape-pipe on CPUs 3 and 4), twin (two plain
# compiles at once, on CPUs 3 and 11), four (four at once on CPUs 2 to 5), eight (eight at once on CPUs 0 to 7),
# fourteen (fourteen at once on both hardware threads of seven cores: CPUs 0, 1, 3 to 7 and their siblings 8, 9, 11 to
# 15; CPU 10, core 2's second thread, was offline on 2026-12-06).
# A line of the log: TAG MODE UNIT ROUND VARIANT T seconds +- spread (for the modes at once: of the whole batch,
# with the shell that starts it).
set -u
tag=$1; mode=$2; rounds=$3; runs=$4; unit=$5; shift 5
variants=("$@")
D=/dev/shm/3743-claude-next
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
KIT=$D/radkit/raddebugger-tape-5b0d5f6
O=$D/o/$tag-$mode-w; mkdir -p $O
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 240 "$@"; }
sq=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
cd $KIT/raddebugger/build && source ../../options.sh
if [ "$unit" = sqlite3 ]; then dir=$SQ; args=("${sq[@]}"); else dir=$KIT/raddebugger/build; args=(); for a in "${rad_flags[@]}"; do [ "$a" = --tape ] || args+=("$a"); done; args+=(../src/$unit.c); fi
case $mode in one) cpus="3"; path=--tape; at_once=0;; pipe1) cpus="3,11"; path=--tape-pipe; at_once=0;; pipe2) cpus="3,4"; path=--tape-pipe; at_once=0;;
  twin) cpus="3 11"; path=--tape; at_once=1;; four) cpus="2 3 4 5"; path=--tape; at_once=1;; eight) cpus="0 1 2 3 4 5 6 7"; path=--tape; at_once=1;;
  fourteen) cpus="0 8 1 9 3 11 4 12 5 13 6 14 7 15"; path=--tape; at_once=1;; *) echo "mode?"; exit 1;; esac
name=$(basename $unit)
echo "== $(date -u +%FT%TZ) $tag $mode $name rounds $rounds runs $runs variants ${variants[*]} cpus $cpus"; cat /proc/loadavg
n=${#variants[@]}
for r in $(seq $rounds); do
  for k in $(seq 0 $((n - 1))); do
    v=${variants[$(((k + r) % n))]}
    ( cd $dir && lock bash -c '
      tag=$1; mode=$2; name=$3; r=$4; v=$5; runs=$6; cpus=$7; C=$8; out=$9; shift 9
      at_once=$1; shift
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      if [ $at_once = 0 ]; then
        for i in 1 2 3; do taskset -c $cpus $C "$@" -o $out; done
        echo "$tag $mode $name $r $v T $(taskset -c $cpus perf stat -e task-clock:u -r $runs $C "$@" -o $out 2>&1 | grep "elapsed" | awk "{print \$1, \$2, \$3, \$4, \$5, \$6, \$7}")"
      else
        export C out cpus
        batch="for c in \$cpus; do taskset -c \$c \$C \"\$@\" -o \$out.\$c & done; wait"
        for i in 1 2 3; do bash -c "$batch" _ "$@"; done
        echo "$tag $mode $name $r $v T $(perf stat -e task-clock:u -r $runs bash -c "$batch" _ "$@" 2>&1 | grep "elapsed" | awk "{print \$1, \$2, \$3, \$4, \$5, \$6, \$7}")"
      fi
      echo "   busy $r $v before: $before"; echo "   busy $r $v after:  $(busy)"
      ' _ "$tag" "$mode" "$name" "$r" "$v" "$runs" "$cpus" "$D/bin/$v" "$O/$v.o" "$at_once" $path "${args[@]}" )
  done
done
rm -rf $O
echo "== $(date -u +%FT%TZ) done $tag $mode $name"; cat /proc/loadavg
