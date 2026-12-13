#!/bin/bash
# ab.sh OUTDIR ROUNDS NAME... : runs benchmark-executable --only unwind by ~/buster-fast-bench/4477-claude/bin/NAME,
# each name in turn on CPU 2, the order rotated every round, the 9700X's lock held for each run alone.
set -u
out=$1
rounds=$2
shift 2
mkdir -p "$out"
export EXCLUSIVE_OWNER=claude-4477 EXCLUSIVE_TITLE="GitHub issue #4477" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4477
names=("$@")
n=${#names[@]}
for r in $(seq 1 "$rounds"); do
    for k in $(seq 0 $((n - 1))); do
        name=${names[$(( (k + r) % n ))]}
        timeout 900 ~/buster-fast-bench/exclusive.sh taskset -c 2 ~/buster-fast-bench/4477-claude/bin/"$name" benchmark-executable --only unwind ${BENCH_ARGS:-} > "$out/$name-$r.txt" 2> "$out/$name-$r.err"
        echo "$name $r $?" >> "$out/log"
    done
done
