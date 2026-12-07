#!/bin/bash
# bm.sh OUT ROUNDS COMPILER...: benchmark-foreign's archive-members link of 102,400 workers (51 runs, CPU 2) by each
# compiler in turn, with its page faults, ROUNDS times, each run under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='foreign header and symbol reports' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
out=$1; rounds=$2; shift 2
rm -rf $out; mkdir -p $out
for round in $(seq 1 $rounds); do
    for c in "$@"; do
        ~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf stat -e page-faults,minor-faults,dTLB-load-misses -o $out/$c.stat --append -- taskset -c 2 ./compiler-$c benchmark-foreign --functions 102400 --kinds members --runs 51 >> $out/$c.txt 2>&1
        echo "status $?" >> $out/$c.txt
    done
done
echo done > $out/done
