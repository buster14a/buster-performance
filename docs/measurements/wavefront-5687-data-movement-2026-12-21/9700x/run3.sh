#!/bin/bash
# One hold on the 9700X: the hermetic units under perf stat, counters in groups of five (the NMI watchdog holds the sixth counter; never multiplexed).
set -u
cd "$(dirname "$0")"
. ./units.sh
chmod +x wf-cc
mkdir -p /dev/shm/dm
exec > results3.txt 2>&1
echo "== host"; uname -n; uname -r; date -u +%FT%TZ; sha256sum wf-cc
echo "== before"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
cat /sys/kernel/mm/transparent_hugepage/enabled
G6='{instructions,cycles,branch-instructions,branch-misses,ex_ret_ops}:u'
G7='{instructions,ex_ret_ops,de_src_op_disp.all,ls_dispatch.ld_dispatch,ls_dispatch.store_dispatch}:u'
for u in $UNITS; do
    v=args_$u
    taskset -c 2 ./wf-cc ${!v} || { echo "FAILED $u"; exit 1; }
    sha256sum /dev/shm/dm/$u.o
    for g in "$G6" "$G7"; do
        echo "== $u $g"
        taskset -c 2 perf stat -x, -r 15 -e "$g" -e page-faults -- ./wf-cc ${!v}
    done
done
echo "== after"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
rm -rf /dev/shm/dm
