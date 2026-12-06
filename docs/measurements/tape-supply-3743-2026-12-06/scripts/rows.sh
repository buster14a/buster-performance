#!/bin/bash
# rows.sh TAG RUNS UNITS COMPILER...: whole compiles on one hardware thread (CPU 3) for each COMPILER (a name under
# bin/), interleaved by unit and repeated twice: one lock hold a row, three warm compiles and an uncounted perf stat
# inside it, then two perf stat -r RUNS of five counters each: the usual four, and the front end's (op-cache misses,
# ops from the decoders, dispatch slots with no op from the front end, mispredicted branches).
set -u
tag=$1; runs=$2; unitlist=$3; shift 3
D=/dev/shm/3743-claude-next
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
KIT=$D/radkit/raddebugger-tape-5b0d5f6
O=$D/o/$tag; mkdir -p $O
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 300 "$@"; }
export -f lock
one() { # one LABEL COMPILER DIR ARGS...
    local label=$1 C=$2 dir=$3; shift 3
    ( cd $dir && lock bash -c '
      label=$1; C=$2; runs=$3; O=$4; shift 4
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      rm -f $O/a.o
      for i in 1 2 3; do taskset -c 3 $C "$@" -o $O/a.o; st=$?; done
      sha=none; [ -f $O/a.o ] && sha=$(sha256sum < $O/a.o | cut -c1-12)
      comment=$(readelf -p .comment $O/a.o 2>/dev/null | grep -o "buster[a-z -]*" | head -1)
      taskset -c 3 perf stat -e cycles:u -r 3 $C "$@" -o $O/a.o > /dev/null 2>&1
      taskset -c 3 perf stat -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock -r $runs $C "$@" -o $O/a.o 2>&1 | awk -v l="$label" -v s="$sha" -v st="$st" -v cm="$comment" "/cycles:u/{cu=\$1} /cycles:k/{ck=\$1} /instructions:u/{iu=\$1} /branch-misses/{bm=\$1} /task-clock/{tc=\$1} /elapsed/{el=\$1; pm=\$3} END{printf \"%-38s wall %8.3f ms (+-%s) task %7.2f ms  user %s  kernel %s  instr %s  miss %s  status %s obj %s [%s]\n\", l, el*1000, pm, tc, cu, ck, iu, bm, st, s, cm}"
      echo "   front end: $(taskset -c 3 perf stat -x, -e cycles:u,op_cache_hit_miss.op_cache_miss:u,de_src_op_disp.x86_decoder:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_src_op_disp.all:u -r $runs $C "$@" -o $O/a.o 2>&1 | awk -F, "{printf \"%s=%s \", \$3, \$1}")"
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      ' _ "$label" "$C" "$runs" "$O" "$@" )
}
echo "== $(date -u +%FT%TZ) tag $tag runs $runs units $unitlist compilers $*"; cat /proc/loadavg
for c in "$@"; do sha256sum $D/bin/$c | cut -c1-16 | tr "\n" " "; echo $c; done
sq=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
cd $KIT/raddebugger/build && source ../../options.sh
unit() { if [ "$1" = sqlite3 ]; then dir=$SQ; args=("${sq[@]}"); else dir=$KIT/raddebugger/build; args=("${rad_flags[@]}" ../src/$1.c); fi; }
for round in 1 2; do
  for u in $unitlist; do
    unit $u
    for c in "$@"; do one "$(basename $u) $c" $D/bin/$c $dir "${args[@]}"; done
  done
done
rm -rf $O
echo "== $(date -u +%FT%TZ) done"; cat /proc/loadavg
