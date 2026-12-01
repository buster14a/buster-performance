#!/usr/bin/env bash
# sampler.sh OUT COUNT INTERVAL BUILD...: COUNT samples of sample-sqlite.sh, each its own hold, INTERVAL seconds apart.
set -u
D=$HOME/buster-fast-bench/1213-claude
out=$1 count=$2 interval=$3; shift 3
mkdir -p "$out"
export EXCLUSIVE_OWNER=claude-1213 EXCLUSIVE_TITLE="#1213: huge-page advice watch, sqlite3.c samples" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1213
for ((s = 1; s <= count; s += 1)); do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 120 $D/scripts/sample-sqlite.sh "$out" "$s" "$@" 2>> "$out/exclusive.txt"
    echo "sample $s status $? $(date -u +%FT%TZ)" >> "$out/status.txt"
    sleep "$interval"
done
echo done >> "$out/status.txt"
