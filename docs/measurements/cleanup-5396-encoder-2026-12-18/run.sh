#!/bin/bash
# Runs on benchpress, detached. Builds the base (d237b628, #5401's head: the bake deleted) and the head (300834c1, #5396's
# encoder and object writer deleted), each under its own hold of the lock. The linker's code is the same in both, so
# the comparison is link-foreign on the same objects: two static programs that the head's test-link prints as assembly
# (2,000 and 100,000 workers), assembled by clang, linked by each build's link-foreign in whole processes on CPU 2
# (time-runs under ab, a Williams order, base-again as the floor). Then benchmark-executable, 3 interleaved rounds; then
# the head's generated-program benchmarks once each, as the new baselines (their inputs are clang's objects now, not
# comparable with the base's).
set -u
export EXCLUSIVE_OWNER=claude-5396
export EXCLUSIVE_TITLE='Cleanup #5396: encoder and object writer deleted, A/B'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5396
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/cleanup-5396b
cd $W || exit 1
for arm in base head; do
    (cd $W/$arm && timeout -k 5 900 $X ./build.sh --config Release > $W/out/build.$arm.txt 2>&1; echo "build $arm exit $?" >> $W/out/status.txt)
    [ -x $W/$arm/build/compiler ] || { echo "build $arm unusable" >> $W/out/status.txt; exit 1; }
    sha256sum $W/$arm/build/compiler >> $W/out/status.txt
done
H=$W/head/build/compiler
B=$W/base/build/compiler
for n in 2000 100000; do
    rm -rf $W/p$n
    timeout -k 5 900 $X $H test-link --functions $n --print-assembly $W/p$n > $W/out/print.$n.txt 2>&1
    echo "print $n exit $?" >> $W/out/status.txt
    d=$W/p$n/static-functions-no-sizes
    timeout -k 5 900 $X bash -c "for s in $d/unit_*.s; do clang -c \$s -o \${s%.s}.o || exit 1; done"
    echo "assemble $n exit $?" >> $W/out/status.txt
done
u2k=$(ls $W/p2000/static-functions-no-sizes/unit_*.o | sort -V)
u100k=$(ls $W/p100000/static-functions-no-sizes/unit_*.o | sort -V)
timeout -k 5 3600 $H ab --rounds 5 --cpu 2 --lock $X $H -- time-runs --runs 11 --copies 2 \
    --build base $B --build head $H --build base-again $B \
    --list link-foreign -static -e _start -o /dev/shm/cleanup-5396-2k $u2k \
    --list link-foreign -static -e _start -o /dev/shm/cleanup-5396-100k $u100k > $W/out/links.txt 2>&1
echo "links exit $?" >> $W/out/status.txt
for check in 2k 100k; do
    timeout -k 5 60 /dev/shm/cleanup-5396-$check > $W/out/run.$check.txt 2>&1; echo "run $check exit $?" >> $W/out/status.txt
done
cmp $W/out/run.2k.txt $W/p2000/static-functions-no-sizes/expected >> $W/out/status.txt 2>&1 && echo "2k output as expected" >> $W/out/status.txt
cmp $W/out/run.100k.txt $W/p100000/static-functions-no-sizes/expected >> $W/out/status.txt 2>&1 && echo "100k output as expected" >> $W/out/status.txt
for round in 1 2 3; do
    if [ $((round % 2)) = 1 ]; then order="base head"; else order="head base"; fi
    for arm in $order; do
        timeout -k 5 600 $X taskset -c 2 $W/$arm/build/compiler benchmark-executable > $W/out/executable.$arm.$round.txt 2> $W/out/executable.$arm.$round.err
        echo "executable $arm $round exit $?" >> $W/out/status.txt
    done
done
timeout -k 5 900 $X $H benchmark-link --linkers link-foreign > $W/out/baseline.link.txt 2>&1; echo "baseline link exit $?" >> $W/out/status.txt
timeout -k 5 900 $X $H benchmark-foreign > $W/out/baseline.foreign.txt 2>&1; echo "baseline foreign exit $?" >> $W/out/status.txt
timeout -k 5 900 $X taskset -c 2 $H benchmark-import > $W/out/baseline.import.txt 2>&1; echo "baseline import exit $?" >> $W/out/status.txt
rm -f /dev/shm/cleanup-5396-2k /dev/shm/cleanup-5396-100k
echo DONE >> $W/out/status.txt
