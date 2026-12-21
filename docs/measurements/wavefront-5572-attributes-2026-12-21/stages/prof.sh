#!/usr/bin/bash
# Count instructions and profile base (a-0) and head (b-0) on sqlite3.c and shell.c, one lock hold per run.
set -u
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-5572 EXCLUSIVE_TITLE='Wavefront #5572 attributes (PR 5777) profile' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5777
lock="$HOME/buster-fast-bench/exclusive.sh"
mkdir -p prof
for x in sqlite3 shell; do
  for side in a b; do
    timeout -k 5 900 "$lock" timeout -k 3 120 taskset -c 2 perf stat -x, -r 9 -e instructions:u,cycles:u,branch-misses:u ./$side-0 -w -c $x.c -o prof/$x-$side.o > prof/stat-$x-$side.txt 2>&1
    timeout -k 5 900 "$lock" timeout -k 3 120 taskset -c 2 perf record -q -e instructions:u -c 20000 -o prof/$x-$side.data -- ./$side-0 -w -c $x.c -o prof/$x-$side.o > prof/rec-$x-$side.txt 2>&1
    timeout -k 5 900 "$lock" timeout -k 3 120 perf report -q -i prof/$x-$side.data --no-children --sort symbol --stdio > prof/rep-$x-$side.txt 2>&1
  done
done
date -u +%FT%TZ > prof/finished
