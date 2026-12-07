#!/bin/bash
# evf.sh NAME...: samples of the fills from L2 (one in 211) of benchmark-bind's joins of 1-atom members that discard
# their group, per compiler-NAME; a hold of the lock per run. bind/evf-NAME.{ips,lines}
set -uo pipefail
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='one bind join' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f evf.status
for name in "$@"; do
    list=1; for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do list=$list,1; done
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf record -q -d -o ../bind/evf-$name.data -e ls_dmnd_fills_from_sys.local_l2:u -c 211 \
        env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$name benchmark-bind --functions 1 --discards $list > /dev/null 2>&1)
    perf script -i bind/evf-$name.data -F ip,sym 2>/dev/null | awk '{c[$1" "$2]+=1} END {for (k in c) print c[k], k}' | sort -rn | head -n 40 > bind/evf-$name.ips
    perf report --stdio --sort symbol,srcline -i bind/evf-$name.data 2>/dev/null | grep -vE '^$|^#' | head -n 40 | sed 's/ *-  *-  *$//' > bind/evf-$name.lines
done
echo done > evf.status
