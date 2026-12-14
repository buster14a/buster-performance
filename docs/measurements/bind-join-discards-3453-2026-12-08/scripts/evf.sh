#!/bin/bash
# evf.sh ATOMS NAME...: IBS op samples of benchmark-bind's joins of ATOMS-atom members that discard their group, per
# compiler-NAME, with each op's store-to-load forward and cancel bits; a hold of the lock per run.
# bind/evf-NAME-ATOMS.txt: address, samples, loads, forwarded, cancelled, own cycles, function, line; by cancelled.
set -uo pipefail
cd ~/buster-fast-bench/3453-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f evf.status
atoms=$1; shift
for name in "$@"; do
    list=$atoms; for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do list=$list,$atoms; done
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf record -q -R -d -o ../bind/evf-$name-$atoms.data -e ibs_op/cnt_ctl=1/ -c 2003 \
        env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$name benchmark-bind --functions 1 --discards $list > /dev/null 2> ../bind/evf-$name-$atoms.err)
    perf script -D -i bind/evf-$name-$atoms.data 2>/dev/null | grep -E '^(IbsOpRip|ibs_op_data|ibs_op_data3):' > bind/evf-$name-$atoms.fields
    head -n 6 bind/evf-$name-$atoms.fields > bind/evf-$name-$atoms.sample
    python3 bind/evf.py < bind/evf-$name-$atoms.fields > bind/evf-$name-$atoms.raw
    awk '{print $1}' bind/evf-$name-$atoms.raw | llvm-addr2line -f -e compiler-$name | paste - - | sed 's|/home/david/buster-fast-bench/3453-claude-epic/tree-[a-z0-9]*/src/buster/compiler/||' > bind/evf-$name-$atoms.where
    paste bind/evf-$name-$atoms.raw bind/evf-$name-$atoms.where | sort -k5,5nr > bind/evf-$name-$atoms.txt
    rm -f bind/evf-$name-$atoms.data bind/evf-$name-$atoms.fields
done
echo done > evf.status
