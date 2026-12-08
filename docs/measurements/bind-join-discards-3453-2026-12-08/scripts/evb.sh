#!/bin/bash
# evb.sh NAME...: a sampled run (cycles, one sample in 20011) of benchmark-bind's joins of 1-atom members that discard
# their group, and one of 2-atom members', per compiler-NAME, a hold of the lock each; bind/evb-NAME-ATOMS.{data,out}
# and per-symbol, per-line and per-address counts.
set -uo pipefail
cd ~/buster-fast-bench/3453-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f evb.status
for name in "$@"; do
    for atoms in 1 2; do
        list=$atoms; for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do list=$list,$atoms; done
        (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 perf record -q -o ../bind/evb-$name-$atoms.data -e cycles:u -c 20011 \
            env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$name benchmark-bind --functions 1 --discards $list > ../bind/evb-$name-$atoms.out 2>&1)
        perf report --stdio --sort symbol,srcline -i bind/evb-$name-$atoms.data 2>/dev/null | grep -vE '^$|^#' | head -n 120 | sed 's/ *-  *-  *$//' > bind/evb-$name-$atoms.lines
        perf script -i bind/evb-$name-$atoms.data -F ip,sym 2>/dev/null | awk '{c[$1" "$2]+=1} END {for (k in c) print c[k], k}' | sort -rn | head -n 160 > bind/evb-$name-$atoms.ips
        perf report --stdio --sort symbol -i bind/evb-$name-$atoms.data 2>/dev/null | grep -vE '^$' | grep -E 'Samples|%' | head -n 24 > bind/evb-$name-$atoms.syms
    done
done
echo done > evb.status
