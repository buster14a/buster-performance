#!/bin/bash
# buster_self's daemon rows with four fresh daemons an arm, alternating.
D=$HOME/buster-fast-bench/5843-claude; cd $D
export EXCLUSIVE_OWNER=claude-5843 EXCLUSIVE_TITLE="buster-ld --incremental's slack (#5843)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5843
~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash -c 'for k in 1 2 3 4; do for a in $([ $((k%2)) = 1 ] && echo base head || echo head base); do echo "$k $a"; python3 scripts/bench-daemon.py --workloads buster_self --skip-bald --skip-sock --bld bin/buster-ld-$a --ldc bin/buster-ldc-$a --compiler-base $PWD/bin/compiler-base --mutate-py scripts/mutate_obj.py --results-dir results/self-repeat/$k-$a; done; done'
echo SELF DONE
