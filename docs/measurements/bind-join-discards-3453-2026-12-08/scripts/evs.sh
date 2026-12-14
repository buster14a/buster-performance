#!/bin/bash
# evs.sh NAME...: counters (perf stat) and samples of failed store-to-load forwards and resyncs for benchmark-bind's
# joins of 1-atom and of 2-atom members that discard their group, per compiler-NAME; a hold of the lock per run.
# bind/evs-NAME-ATOMS.{stat,stli.ips,stli.lines,resync.ips}
set -uo pipefail
cd ~/buster-fast-bench/3453-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f evs.status
for name in "$@"; do
    for atoms in 1 2; do
        list=$atoms; for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do list=$list,$atoms; done
        (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf stat -x, -o ../bind/evs-$name-$atoms.stat \
            -e cycles:u,instructions:u,ls_bad_status2.stli_other:u,ls_stlf:u,bp_redirects.resync:u,ls_int_taken:u,ls_dmnd_fills_from_sys.local_l2:u,ls_dmnd_fills_from_sys.local_ccx:u,ls_dmnd_fills_from_sys.dram_io_near:u,page-faults \
            env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$name benchmark-bind --functions 1 --discards $list > /dev/null 2>&1)
        for event in ls_bad_status2.stli_other bp_redirects.resync; do
            short=${event##*.}
            (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf record -q -o ../bind/evs-$name-$atoms-$short.data -e $event:u -c 211 \
                env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$name benchmark-bind --functions 1 --discards $list > /dev/null 2>&1)
            perf script -i bind/evs-$name-$atoms-$short.data -F ip,sym 2>/dev/null | awk '{c[$1" "$2]+=1} END {for (k in c) print c[k], k}' | sort -rn | head -n 40 > bind/evs-$name-$atoms.$short.ips
            perf report --stdio --sort symbol,srcline -i bind/evs-$name-$atoms-$short.data 2>/dev/null | grep -vE '^$|^#' | head -n 40 | sed 's/ *-  *-  *$//' > bind/evs-$name-$atoms.$short.lines
        done
    done
done
echo done > evs.status
