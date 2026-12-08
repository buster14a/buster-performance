#!/bin/bash
# r1.sh OUT N [ENV...]: N processes of compiler-diag's references rows, each under its own hold of the lock, on CPU 2.
cd ~/buster-fast-bench/4481-claude || exit 1
export EXCLUSIVE_OWNER=claude-4481 EXCLUSIVE_TITLE='plain blocks row modes (#4481)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4481
out=$1; n=$2; shift 2
mkdir -p $out
for ((i = 0; i < n; i++)); do
    env "$@" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 taskset -c 2 ./compiler-diag benchmark-executable --only references > $out/$i.txt 2>&1
done
echo done > $out/done
