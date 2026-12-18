#!/bin/sh
# Runs on benchpress, detached. Builds the base (main 88f18be9) and the head (c2f68b2d, #5383.s first piece), each
# under its own hold of the lock, then runs four benchmarks in interleaved rounds, each run under its own hold, the
# order of the arms alternating by round.
set -u
export EXCLUSIVE_OWNER=claude-5383
export EXCLUSIVE_TITLE='Cleanup #5383: assembler, disassembler, semantics deleted, A/B'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5383
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/cleanup-5383
cd $W || exit 1
for arm in base head; do
    (cd $W/$arm && timeout -k 5 900 $X ./build.sh --config Release > $W/out/build.$arm.txt 2>&1; echo "build $arm exit $?" >> $W/out/status.txt)
    [ -x $W/$arm/build/compiler ] || { echo "build $arm unusable" >> $W/out/status.txt; exit 1; }
    sha256sum $W/$arm/build/compiler >> $W/out/status.txt
done
for round in 1 2 3 4 5; do
    for bench in import link executable foreign; do
        if [ $((round % 2)) = 1 ]; then order="base head"; else order="head base"; fi
        for arm in $order; do
            case $bench in link) options="--linkers link-foreign" ;; *) options="" ;; esac
            timeout -k 5 600 $X $W/$arm/build/compiler benchmark-$bench $options > $W/out/$bench.$arm.$round.txt 2> $W/out/$bench.$arm.$round.err
            echo "$bench $arm $round exit $?" >> $W/out/status.txt
        done
    done
done
echo DONE >> $W/out/status.txt
