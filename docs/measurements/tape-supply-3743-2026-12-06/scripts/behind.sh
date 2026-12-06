#!/bin/bash
# behind.sh TAG [COUNT]: behind.c's two modes by how long the chain is (CHAIN multiplications of three cycles), carried
# from block to block or begun anew in each, with the jump's target at once (LATE 0) or 12 cycles late (LATE 4);
# 128 blocks (16 KB, in the op cache), on CPU 3, a lock hold a point: three runs unmeasured, then two rows of five
# counters, three runs a row. Then op samples of six points (as ibsop.sh records them), for what the samples read
# where it is known how long older work outlasts the jump. The build is a hold of its own.
# A line of the log: behind KIND LATE CHAIN MODE ROW event=value(spread%)...
set -u
tag=$1; count=${2:-20000000}
D=/dev/shm/3743-claude-next
W=~/buster-fast-bench/3743-claude-next
P=$W/logs/prof-$tag; mkdir -p $D/bin $D/o $P
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 "$@"; }
lock $clang -O2 -Wall -o $D/bin/behind $W/scripts/behind.c
A=cycles:u,instructions:u,ex_ret_brn_misp:u,de_src_op_disp.all:u,ex_ret_ops:u
B=cycles:u,de_op_queue_empty:u,ex_no_retire.empty:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,ex_no_retire.not_complete:u
echo "== $(date -u +%FT%TZ) $tag behind $(sha256sum $D/bin/behind | cut -c1-16) source $(sha256sum $W/scripts/behind.c | cut -c1-16) count $count"; cat /proc/loadavg
point() { # point KIND LATE CHAIN
  lock bash -c '
    kind=$1; late=$2; k=$3; count=$4; R=$5; A=$6; B=$7
    busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
    before=$(busy)
    for m in cycle random; do
      for i in 1 2 3; do taskset -c 3 $R 128 $m $count $k $kind $late; done
      for g in A B; do
        case $g in A) ev=$A;; B) ev=$B;; esac
        echo "behind $kind $late $k $m $g $(taskset -c 3 perf stat -x, -e $ev -r 3 $R 128 $m $count $k $kind $late 2>&1 | awk -F, "{printf \"%s=%s(%s) \", \$3, \$1, \$4}")"
      done
    done
    echo "   busy $kind $late $k before: $before"; echo "   busy $kind $late $k after:  $(busy)"
  ' _ $1 $2 $3 $count $D/bin/behind "$A" "$B"
}
for k in 0 2 4 6 8 10 12 16; do point carried 0 $k; done
for k in 0 2 4 6 8 10 12 16; do point local 0 $k; done
for k in 0 4 8 12 16; do point carried 4 $k; done
record() { # record NAME COMMAND...
  local name=$1; shift
  lock bash -c '
      O=$1; P=$2; name=$3; shift 3
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      taskset -c 3 perf record -q --raw-samples -e ibs_op/cnt_ctl=1/ -c 100000 -o $O/$name.data -- "$@" 2>&1 | tail -2
      after=$(busy)
      perf script -i $O/$name.data -F comm,ip,sym,symoff 2>/dev/null | awk "{print \$1, \$2, \$3}" | xz -6 > $P/$name.syms.xz
      perf script -i $O/$name.data -D 2>/dev/null | grep -E "^ibs_op_ctl:|^ibs_op_data:|^ibs_op_data3:" | awk "{print \$1, \$2}" | xz -6 > $P/$name.raw.xz
      echo "ibsop $name -c 100000: $(xz -dc $P/$name.syms.xz | wc -l) samples, $(xz -dc $P/$name.raw.xz | grep -c ^ibs_op_ctl) raw"
      echo "   busy $name before: $before"; echo "   busy $name after:  $after"
      rm -f $O/$name.data
  ' _ $D/o $P $name "$@"
}
for k in 0 4 8; do record local-$k $D/bin/behind 128 random 200000000 $k local 0; done
for k in 4 8 12; do record carried-$k $D/bin/behind 128 random 200000000 $k carried 0; done
echo "== $(date -u +%FT%TZ) done $tag behind"; cat /proc/loadavg
