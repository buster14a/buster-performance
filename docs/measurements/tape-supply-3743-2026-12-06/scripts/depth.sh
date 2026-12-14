#!/bin/bash
# depth.sh [COUNT]: depth.c's two modes by how late the jump is resolved (DEPTH multiplications of three cycles), for
# code in the op cache (256 blocks, 16 KB) and code read from the second-level cache (2,048 blocks, 128 KB), on CPU 3,
# a lock hold a point: three runs unmeasured, then two rows of five counters, three runs a row. A line of the log:
# depth BLOCKS DEPTH MODE ROW event=value(spread%)...
set -u
count=${1:-20000000}
D=/dev/shm/3743-claude-next
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 "$@"; }
A=cycles:u,instructions:u,ex_ret_brn_misp:u,de_src_op_disp.all:u,ex_ret_ops:u
B=cycles:u,de_op_queue_empty:u,ex_no_retire.empty:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,ex_no_retire.not_complete:u
echo "== $(date -u +%FT%TZ) depth $(sha256sum $D/bin/depth | cut -c1-16) count $count"; cat /proc/loadavg
for s in 256 2048; do
  for k in 0 1 2 3 4 6 8; do
    lock bash -c '
      s=$1; count=$2; R=$3; A=$4; B=$5; k=$6
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      for m in cycle random; do
        for i in 1 2 3; do taskset -c 3 $R $s $m $count $k; done
        for g in A B; do
          case $g in A) ev=$A;; B) ev=$B;; esac
          echo "depth $s $k $m $g $(taskset -c 3 perf stat -x, -e $ev -r 3 $R $s $m $count $k 2>&1 | awk -F, "{printf \"%s=%s(%s) \", \$3, \$1, \$4}")"
        done
      done
      echo "   busy $s $k before: $before"; echo "   busy $s $k after:  $(busy)"
    ' _ $s $count $D/bin/depth "$A" "$B" $k
  done
done
echo "== $(date -u +%FT%TZ) done depth"; cat /proc/loadavg
