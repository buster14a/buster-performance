#!/bin/bash
# evu.sh NAME...: retired µops, dispatch sources and stalls of benchmark-bind's joins of 1- and 2-atom members that
# discard their group, per compiler-NAME; a hold of the lock per run. bind/evu-NAME-ATOMS.{stat,out}
set -uo pipefail
cd ~/buster-fast-bench/3453-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f evu.status
for name in "$@"; do
    for atoms in 1 2; do
        list=$atoms; for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do list=$list,$atoms; done
        (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf stat -x, -o ../bind/evu-$name-$atoms.stat \
            -e cycles:u,instructions:u,ex_ret_ops:u,de_src_op_disp.all:u,de_dis_ops_from_decoder.any_fp_dispatch:u,ls_bad_status2.stli_other:u,ex_ret_brn_misp:u,de_no_dispatch_per_slot.backend_stalls:u \
            env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$name benchmark-bind --functions 1 --discards $list > ../bind/evu-$name-$atoms.out 2>&1)
    done
done
echo done > evu.status
