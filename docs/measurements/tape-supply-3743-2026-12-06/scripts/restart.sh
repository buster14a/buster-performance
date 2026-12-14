#!/bin/bash
# restart.sh [COUNT]: restart.c's two modes over a range of code sizes on CPU 3, a lock hold a size: three runs
# unmeasured, then two rows of five counters, three runs a row. A line of the log:
# restart BLOCKS MODE ROW event=value(spread%)...
set -u
count=${1:-20000000}
D=/dev/shm/3743-claude-next
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 "$@"; }
A=cycles:u,instructions:u,ex_ret_brn_misp:u,op_cache_hit_miss.op_cache_miss:u,de_op_queue_empty:u
B=cycles:u,ic_cache_fill_l2:u,de_src_op_disp.x86_decoder:u,ex_no_retire.empty:u,de_no_dispatch_per_slot.no_ops_from_frontend:u
echo "== $(date -u +%FT%TZ) restart $(sha256sum $D/bin/restart | cut -c1-16) count $count"; cat /proc/loadavg
for s in 4 16 64 128 192 256 320 384 512 768 1024 2048 4096 8192 16384; do
  lock bash -c '
    s=$1; count=$2; R=$3; A=$4; B=$5
    busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
    before=$(busy)
    for m in cycle random; do
      for i in 1 2 3; do taskset -c 3 $R $s $m $count; done
      for g in A B; do
        case $g in A) ev=$A;; B) ev=$B;; esac
        echo "restart $s $m $g $(taskset -c 3 perf stat -x, -e $ev -r 3 $R $s $m $count 2>&1 | awk -F, "{printf \"%s=%s(%s) \", \$3, \$1, \$4}")"
      done
    done
    echo "   busy $s before: $before"; echo "   busy $s after:  $(busy)"
  ' _ $s $count $D/bin/restart "$A" "$B"
done
echo "== $(date -u +%FT%TZ) done restart"; cat /proc/loadavg
