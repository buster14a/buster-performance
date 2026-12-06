#!/bin/bash
# top2.sh COMPILER TAG [RUNS]: the front end's share of the tape path's compile, split. Rows of five counters (each its
# own lock hold, CPU 3): slots starved for a whole cycle (latency) against starved in part (bandwidth), op-cache and
# instruction-cache lookups and misses, the branch predictor's early and late corrections, the kinds of branches, and
# the cycles nothing retired by reason. Then profiles by address for sqlite3.c: op-cache misses, instruction-cache
# misses, empty-queue cycles, early redirects, and fetch samples (IBS) with each fetch's latency and what it missed.
set -u
C=$1; tag=$2; runs=${3:-10}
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
prof() { # prof NAME EVENT PERIOD REPS DIR ARGS...: samples by function, and every sample's address
    local name=$1 event=$2 period=$3 reps=$4 dir=$5; shift 5
    ( cd $dir && lock bash -c '
      name=$1; event=$2; period=$3; reps=$4; C=$5; O=$6; P=$7; shift 7
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      for i in 1 2 3; do taskset -c 3 $C "$@" -o $O/a.o; done
      export C O reps
      f=$(echo $event | tr ".:/=," "_____")
      taskset -c 3 perf record -q -e $event -c $period -o $O/$name.$f.data -- bash -c "for i in \$(seq \$reps); do \$C \"\$@\" -o \$O/a.o; done" _ "$@" 2>&1 | tail -2
      perf report -i $O/$name.$f.data --stdio --sort sym -n 2>/dev/null | grep -v "^#" | grep -v "^$" > $P/$name.$f.txt
      perf script -i $O/$name.$f.data -F comm,ip,sym,symoff 2>/dev/null | grep "^ *compiler" | awk "{print \$2, \$3}" | xz -6 > $P/$name.$f.script.xz
      echo "prof $name $event -c $period x$reps: $(grep -c . $P/$name.$f.txt) symbols, $(awk "{s+=\$2} END{print s}" $P/$name.$f.txt) samples"
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      rm -f $O/$name.$f.data
      ' _ "$name" "$event" "$period" "$reps" "$C" "$O" "$P" "$@" )
}
ibs() { # ibs NAME PERIOD REPS DIR ARGS...: fetch samples, each with its latency and its misses
    local name=$1 period=$2 reps=$3 dir=$4; shift 4
    ( cd $dir && lock bash -c '
      name=$1; period=$2; reps=$3; C=$4; O=$5; P=$6; shift 6
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      for i in 1 2 3; do taskset -c 3 $C "$@" -o $O/a.o; done
      export C O reps
      taskset -c 3 perf record -q --raw-samples -e ibs_fetch/rand_en=1/ -c $period -o $O/$name.ibs.data -- bash -c "for i in \$(seq \$reps); do \$C \"\$@\" -o \$O/a.o; done" _ "$@" 2>&1 | tail -2
      perf script -i $O/$name.ibs.data -F comm,ip,sym,symoff 2>/dev/null | awk "{print \$1, \$2, \$3}" | xz -6 > $P/$name.ibs.syms.xz
      perf script -i $O/$name.ibs.data -D 2>/dev/null | grep -E "^ibs_fetch_ctl|^IbsFetchLinAd|^c_ic_ibs_extd_ctl" | sed -e "s/^ibs_fetch_ctl:\t[0-9a-f]* //" | xz -6 > $P/$name.ibs.raw.xz
      echo "ibs $name -c $period x$reps: $(xz -dc $P/$name.ibs.syms.xz | wc -l) samples, $(xz -dc $P/$name.ibs.raw.xz | grep -c MaxCnt) raw"
      echo "   busy before: $before"; echo "   busy after:  $(busy)"
      rm -f $O/$name.ibs.data
      ' _ "$name" "$period" "$reps" "$C" "$O" "$P" "$@" )
}
echo "== $(date -u +%FT%TZ) compiler $C runs $runs"; cat /proc/loadavg
sha256sum $C | cut -c1-16
sq=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
cd $KIT/raddebugger/build && source ../../options.sh
unit() { if [ "$1" = sqlite3 ]; then dir=$SQ; args=("${sq[@]}"); else dir=$KIT/raddebugger/build; args=("${rad_flags[@]}" ../src/$1.c); fi; }
W=cycles:u,instructions:u
I=cycles:u,cpu/event=0x1a0,umask=0x1,cmask=0x8,name=starved_cycles/u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_op_queue_empty:u,op_cache_hit_miss.all_op_cache_accesses:u
J=cycles:u,bp_de_redirect:u,bp_l2_btb_correct:u,bp_dyn_ind_pred:u,ex_ret_ind_brch_instr:u
K=cycles:u,ic_tag_hit_miss.instruction_cache_miss:u,ic_tag_hit_miss.all_instruction_cache_accesses:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u
M=cycles:u,ex_ret_brn_tkn:u,ex_ret_cond:u,ex_ret_near_ret:u,ex_ret_uncond_brnch_instr:u
N=cycles:u,ex_no_retire.all:u,ex_no_retire.empty:u,ex_no_retire.not_complete:u,ex_no_retire.load_not_complete:u
Q=cycles:u,bp_l1_tlb_miss_l2_tlb_hit:u,ex_ret_ucode_ops:u,ex_ret_brn_tkn_misp:u,ex_ret_msprd_brnch_instr_dir_msmtch:u
R=cycles:u,ex_ret_near_ret_mispred:u,ex_ret_uncond_brnch_instr_mispred:u,ex_ret_fused_instr:u,op_cache_hit_miss.op_cache_miss:u
for u in sqlite3 raddbg_server/raddbg_server_main; do
  unit $u; n=$(basename $u)
  row "$n warm" $W $dir "${args[@]}"
  row "$n I" $I $dir "${args[@]}"
  row "$n J" $J $dir "${args[@]}"
  row "$n K" $K $dir "${args[@]}"
  row "$n M" $M $dir "${args[@]}"
  row "$n N" $N $dir "${args[@]}"
  row "$n Q" $Q $dir "${args[@]}"
  row "$n R" $R $dir "${args[@]}"
done
unit sqlite3
prof sqlite3 op_cache_hit_miss.op_cache_miss:u 20011 40 $dir "${args[@]}"
prof sqlite3 ic_tag_hit_miss.instruction_cache_miss:u 1009 40 $dir "${args[@]}"
prof sqlite3 de_op_queue_empty:u 40009 40 $dir "${args[@]}"
prof sqlite3 bp_de_redirect:u 1009 40 $dir "${args[@]}"
prof sqlite3 cycles:u 50021 40 $dir "${args[@]}"
ibs sqlite3 20000 40 $dir "${args[@]}"
rm -rf $O
echo "== $(date -u +%FT%TZ) done"; cat /proc/loadavg
