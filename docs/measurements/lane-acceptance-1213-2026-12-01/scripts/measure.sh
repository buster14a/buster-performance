#!/usr/bin/env bash
# measure.sh ROUNDS OUT BUILD...: round 0 a warm-up, then ROUNDS rounds, each its own hold of the lock.
set -u
D=$HOME/buster-fast-bench/1213-claude
rounds=$1 out=$2; shift 2
mkdir -p "$out"
export EXCLUSIVE_OWNER=claude-1213 EXCLUSIVE_TITLE="#1213: #3541's eight-lane acceptance" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1213
for ((r = 0; r <= rounds; r += 1)); do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 600 $D/scripts/round.sh "$out" "$r" "$@" 2>> "$out/exclusive.txt"
    echo "round $r status $? $(date -u +%FT%TZ)" >> "$out/status.txt"
done
echo done >> "$out/status.txt"
