#!/bin/bash
# evj.sh ATOMS NAME...: IBS op samples with their raw registers (an op's tag-to-retire and completion-to-retire counts)
# of benchmark-bind's joins of ATOMS-atom members that discard their group, per compiler-NAME; a hold of the lock per
# run. bind/evj-NAME-ATOMS.txt has, per instruction address, the samples, the cycles from tag to completion summed (the
# op's own wait) and from completion to retirement (its wait for older ops), and the symbol.
set -uo pipefail
cd ~/buster-fast-bench/3453-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f evj.status
atoms=$1; shift
for name in "$@"; do
    list=$atoms; for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do list=$list,$atoms; done
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf record -q -R -d -o ../bind/evj-$name-$atoms.data -e ibs_op/cnt_ctl=1/ -c 5003 \
        env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$name benchmark-bind --functions 1 --discards $list > /dev/null 2> ../bind/evj-$name-$atoms.err)
    perf script -D -i bind/evj-$name-$atoms.data 2>/dev/null | python3 bind/evj.py > bind/evj-$name-$atoms.raw
    awk '{print $1}' bind/evj-$name-$atoms.raw | llvm-addr2line -f -e compiler-$name | paste - - > bind/evj-$name-$atoms.where
    paste bind/evj-$name-$atoms.raw bind/evj-$name-$atoms.where | sort -k3,3nr > bind/evj-$name-$atoms.txt
    rm -f bind/evj-$name-$atoms.data
done
echo done > evj.status
