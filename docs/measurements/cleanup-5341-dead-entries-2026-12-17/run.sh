#!/bin/sh
# Runs on benchpress, detached. Builds main (base) and the #5341 head, each under its own hold of the lock, then runs
# four benchmarks in interleaved rounds, each run under its own hold, the order of the arms alternating by round.
set -u
export EXCLUSIVE_OWNER=claude-5341
export EXCLUSIVE_TITLE='Cleanup #5341: uncalled -l import removed, A/B'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5341
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/cleanup-5341
cd $W || exit 1
for round in 1 2 3 4 5; do
    for bench in import link executable foreign; do
        if [ $((round % 2)) = 1 ]; then order="base head"; else order="head base"; fi
        for arm in $order; do
            case $bench in link) options="--linkers link-foreign" ;; *) options="" ;; esac
            timeout -k 5 600 $X $W/$arm/build/compiler benchmark-$bench $options > $W/out2/$bench.$arm.$round.txt 2> $W/out2/$bench.$arm.$round.err
            echo "$bench $arm $round exit $?" >> $W/out2/status.txt
        done
    done
done
echo DONE >> $W/out2/status.txt
