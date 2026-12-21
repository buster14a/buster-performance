#!/bin/bash
# One hold on the 9700X: the hermetic units under perf stat, counters in groups of five (the NMI watchdog holds the sixth counter; never multiplexed).
set -u
cd "$(dirname "$0")"
. ./units.sh
chmod +x wf-cc
mkdir -p /dev/shm/dm
exec > results2.txt 2>&1
echo "== host"; uname -n; uname -r; date -u +%FT%TZ; sha256sum wf-cc
echo "== before"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
cat /sys/kernel/mm/transparent_hugepage/enabled
G1='{instructions,cycles,ls_dispatch.ld_dispatch,ls_dispatch.store_dispatch,ls_dispatch.ld_st_dispatch}:u'
G2='{instructions,ls_stlf,ls_any_fills_from_sys.all,ls_dmnd_fills_from_sys.all,ls_hw_pf_dc_fills.all}:u'
G3='{instructions,ls_any_fills_from_sys.local_l2,ls_any_fills_from_sys.local_ccx,ls_any_fills_from_sys.dram_io_all,l2_fill_rsp_src.all}:u'
G4='{instructions,cycles,l2_request_g1.all_dc,l2_cache_req_stat.dc_access_in_l2,l2_cache_req_stat.dc_hit_in_l2}:u'
G5='{instructions,cycles,ls_any_fills_from_sys.all,ls_dispatch.store_dispatch,ls_dispatch.ld_dispatch}:k'
for u in $UNITS; do
    v=args_$u
    taskset -c 2 ./wf-cc ${!v} || { echo "FAILED $u"; exit 1; }
    sha256sum /dev/shm/dm/$u.o
    for g in "$G1" "$G2" "$G3" "$G4" "$G5"; do
        echo "== $u $g"
        taskset -c 2 perf stat -x, -r 15 -e "$g" -e page-faults -- ./wf-cc ${!v}
    done
done
echo "== after"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
rm -rf /dev/shm/dm
