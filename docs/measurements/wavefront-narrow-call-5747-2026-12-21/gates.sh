#!/bin/sh
# wf_gates for #5557/#5669, one gate per lock grant. $1: worktree (base or head).
set -u
W=$HOME/buster-fast-bench/5669-claude
TAG=$1
R=$W/$TAG
T=/dev/shm/wf_gates_5669_$TAG
export PATH=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH
rm -rf $T
mkdir -p $W/gates
cd $R || exit 1
for g in build self tile ctest sqlite lua musl rad san; do
    echo "== gate $g $(date -u)"
    $W/lock.sh timeout -k 5 900 $W/bin/$TAG/wf_gates --only $g --repo $R --tmp $T --keep-tmp --inputs $W/inputs > $W/gates/$TAG-$g.log 2>&1
    rc=$?
    grep -E "GATE|PASS|FAIL" $W/gates/$TAG-$g.log | tail -6
    [ $rc -eq 0 ] || { echo "GATE $g FAILED rc=$rc"; exit 1; }
done
rm -rf $T
echo ALL-GATES-DONE
