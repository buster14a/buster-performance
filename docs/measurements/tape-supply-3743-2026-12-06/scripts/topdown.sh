#!/bin/bash
# topdown.sh COMPILER TAG: what limits the tape path's compile on one hardware thread (CPU 3), by Zen 5's dispatch-slot
# counters: slots with no op from the front end, slots stalled by the back end, ops dispatched and retired (the rest
# were flushed), the ops' source (the op cache or the decoders), and the redirects. Five counters a row at most (the
# 9700X has five free), each row its own lock hold; then the same events sampled by function for sqlite3.c.
set -u
C=$1; tag=$2; runs=${3:-20}
D=/dev/shm/3743-claude-next
L=$HOME/buster-fast-bench/3743-claude-next/logs
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
KIT=$D/radkit/raddebugger-tape-5b0d5f6
O=$D/o/$tag; P=$L/prof-$tag; mkdir -p $O $P
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 300 "$@"; }
export -f lock
row() { # row LABEL EVENTS DIR ARGS...
    local label=$1 events=$2 dir=$3; shift 3
    ( cd $dir && lock bash -c '
      label=$1; events=$2; C=$3; runs=$4; O=$5; shift 5
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      for i in 1 2 3; do taskset -c 3 $C "$@" -o $O/a.o; done
      taskset -c 3 perf stat -x, -e $events -r 3 $C "$@" -o $O/a.o > /dev/null 2>&1
      echo "$label: $(taskset -c 3 perf stat -x, -e $events -r $runs $C "$@" -o $O/a.o 2>&1 | awk -F, "{printf \"%s=%s(%s) \", \$3, \$1, \$4}")"
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      ' _ "$label" "$events" "$C" "$runs" "$O" "$@" )
}
prof() { # prof NAME EVENT PERIOD REPS DIR ARGS...
    local name=$1 event=$2 period=$3 reps=$4 dir=$5; shift 5
    ( cd $dir && lock bash -c '
      name=$1; event=$2; period=$3; reps=$4; C=$5; O=$6; P=$7; shift 7
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      for i in 1 2 3; do taskset -c 3 $C "$@" -o $O/a.o; done
      export C O reps
      f=$(echo $event | tr ".:" "__")
      taskset -c 3 perf record -q -e $event -c $period -o $O/$name.$f.data -- bash -c "for i in \$(seq \$reps); do \$C \"\$@\" -o \$O/a.o; done" _ "$@" 2>&1 | tail -2
      perf report -i $O/$name.$f.data --stdio --sort sym -n 2>/dev/null | grep -v "^#" | grep -v "^$" > $P/$name.$f.txt
      echo "prof $name $event -c $period x$reps: $(grep -c . $P/$name.$f.txt) symbols, $(awk "{s+=\$2} END{print s}" $P/$name.$f.txt) samples"
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      rm -f $O/$name.$f.data
      ' _ "$name" "$event" "$period" "$reps" "$C" "$O" "$P" "$@" )
}
echo "== $(date -u +%FT%TZ) compiler $C runs $runs"; cat /proc/loadavg
sha256sum $C | cut -c1-16
sq=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
cd $KIT/raddebugger/build && source ../../options.sh
unit() { if [ "$1" = sqlite3 ]; then dir=$SQ; args=("${sq[@]}"); else dir=$KIT/raddebugger/build; args=("${rad_flags[@]}" ../src/$1.c); fi; }
A=cycles:u,instructions:u,de_src_op_disp.all:u,ex_ret_ops:u,de_no_dispatch_per_slot.no_ops_from_frontend:u
B=cycles:u,de_no_dispatch_per_slot.backend_stalls:u,de_no_dispatch_per_slot.smt_contention:u,de_src_op_disp.op_cache:u,de_src_op_disp.x86_decoder:u
E=cycles:u,ex_ret_brn_misp:u,ex_ret_brn_ind_misp:u,bp_redirects.all:u,op_cache_hit_miss.op_cache_miss:u
G=cycles:u,de_op_queue_empty:u,bp_redirects.ex_redir:u,bp_redirects.resync:u,ex_ret_brn:u
H=cycles:u,L1-icache-load-misses:u,L1-dcache-load-misses:u,iTLB-load-misses:u,dTLB-load-misses:u
for u in sqlite3 raddbg/raddbg_main; do
  unit $u; n=$(basename $u)
  row "$n A" $A $dir "${args[@]}"
  row "$n B" $B $dir "${args[@]}"
  row "$n E" $E $dir "${args[@]}"
  row "$n G" $G $dir "${args[@]}"
  row "$n H" $H $dir "${args[@]}"
done
unit sqlite3
prof sqlite3 de_no_dispatch_per_slot.no_ops_from_frontend:u 400009 40 $dir "${args[@]}"
prof sqlite3 de_no_dispatch_per_slot.backend_stalls:u 200003 40 $dir "${args[@]}"
prof sqlite3 de_src_op_disp.x86_decoder:u 100003 40 $dir "${args[@]}"
prof sqlite3 de_src_op_disp.op_cache:u 400009 40 $dir "${args[@]}"
prof sqlite3 ex_ret_ops:u 400009 40 $dir "${args[@]}"
prof sqlite3 de_src_op_disp.all:u 400009 40 $dir "${args[@]}"
rm -rf $O
echo "== $(date -u +%FT%TZ) done"; cat /proc/loadavg
