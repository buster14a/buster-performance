#!/bin/sh
# Runs on benchpress, detached. Builds the base (e89523b5, main) and the head (0d54c906, #5396's bake deletion), each
# under its own hold of the lock, then runs three benchmarks in interleaved rounds, each run under its own hold, the
# order of the arms alternating by round.
set -u
export EXCLUSIVE_OWNER=claude-5396
export EXCLUSIVE_TITLE='Cleanup #5396: the bake deleted, A/B'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5396
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/cleanup-5396a
cd $W || exit 1
for arm in base head; do
    (cd $W/$arm && timeout -k 5 900 $X ./build.sh --config Release > $W/out/build.$arm.txt 2>&1; echo "build $arm exit $?" >> $W/out/status.txt)
    [ -x $W/$arm/build/compiler ] || { echo "build $arm unusable" >> $W/out/status.txt; exit 1; }
    sha256sum $W/$arm/build/compiler >> $W/out/status.txt
done
for round in 1 2 3 4 5; do
    for bench in link foreign executable; do
        if [ $((round % 2)) = 1 ]; then order="base head"; else order="head base"; fi
        for arm in $order; do
            case $bench in link) options="--linkers link-foreign" ;; *) options="" ;; esac
            timeout -k 5 600 $X $W/$arm/build/compiler benchmark-$bench $options > $W/out/$bench.$arm.$round.txt 2> $W/out/$bench.$arm.$round.err
            echo "$bench $arm $round exit $?" >> $W/out/status.txt
        done
    done
done
echo DONE >> $W/out/status.txt
