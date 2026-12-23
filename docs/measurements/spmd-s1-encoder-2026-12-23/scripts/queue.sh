#!/bin/bash
# queue.sh: one hold of the lock after another, each short
D="$HOME/buster-fast-bench/spmd-s1"; cd "$D" || exit 1
export EXCLUSIVE_OWNER=spmd-s1 EXCLUSIVE_LINK='https://github.com/buster14a/buster/issues/6125'
hold() { EXCLUSIVE_TITLE="SPMD S1 encoder: $1" "$HOME/buster-fast-bench/exclusive.sh" timeout 115 bash -c "$2"; echo "$(date +%H:%M:%S) $1: exit $?" >> raw/queue.txt; }
mkdir -p raw
hold "the encoder alone" "./enc.sh"
for n in 0 528 1056 1584 2112 2640 3168 3696; do hold "compile time at placement $n" "./bal.sh 7 $n sqlite radbin lnk lua"; done
hold "instructions" "./cnt.sh 0 sqlite radbin lnk lua"
echo "queue done" >> raw/queue.txt
