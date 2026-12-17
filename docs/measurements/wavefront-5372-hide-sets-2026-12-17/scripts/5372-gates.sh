#!/bin/sh
# wf_gates for #5372, one gate per lock grant. $1: checkout dir, $2: tag.
set -u
R=$1; TAG=$2
K=~/buster-fast-bench/4961-fable52/corpora
export EXCLUSIVE_OWNER=claude-5372 EXCLUSIVE_TITLE="Fix wavefront hide-set pool on deep macro chains" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5372
T=/dev/shm/wf_gates_5372_$TAG
G=/dev/shm/wf_gates_5372_${TAG}_bin
rm -rf $T
cd $R || exit 1
~/buster-fast-bench/exclusive.sh timeout -k 5 300 clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o $G || exit 1
for g in build self tile ctest sqlite lua musl rad san; do
    echo "== gate $g $(date -u)"
    ~/buster-fast-bench/exclusive.sh timeout -k 5 900 $G --only $g --repo $R --tmp $T --keep-tmp --ctest $K/ctest --lua $K/lua-src --lua-scripts $K/lua --rad $K/rad > ~/buster-fast-bench/5372-$TAG-gate-$g.log 2>&1
    rc=$?
    grep -E "GATE|PASS|FAIL" ~/buster-fast-bench/5372-$TAG-gate-$g.log | tail -6
    [ $rc -eq 0 ] || { echo "GATE $g FAILED rc=$rc"; exit 1; }
done
echo ALL-GATES-DONE
