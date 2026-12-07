#!/bin/bash
# evi.sh NAME...: IBS op samples (data addresses, cache misses' latencies) of benchmark-bind's joins of 1-atom members
# that discard their group, per compiler-NAME; a hold of the lock per run. bind/evi-NAME.{data,txt}
set -uo pipefail
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='one bind join' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f evi.status
for name in "$@"; do
    list=1; for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do list=$list,1; done
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf record -q -d -W -o ../bind/evi-$name.data -e ibs_op/cnt_ctl=1/ -c 20011 \
        env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$name benchmark-bind --functions 1 --discards $list > /dev/null 2> ../bind/evi-$name.err)
    perf script -i bind/evi-$name.data -F ip,sym,addr,weight,data_src 2>/dev/null | grep -E 'bind_piece_fits|bind_join' | head -n 60000 > bind/evi-$name.txt
done
echo done > evi.status
