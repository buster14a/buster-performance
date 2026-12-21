#!/usr/bin/bash
# --perf-stages of the bisection variants (built in the cloud container with clang 23.1.8) on sqlite3.c.
set -u
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-5572 EXCLUSIVE_TITLE='Wavefront #5572 attributes (PR 5777) bisect' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5777
lock="$HOME/buster-fast-bench/exclusive.sh"
for v in v0 v5; do
  timeout -k 5 900 "$lock" timeout -k 3 200 taskset -c 2 ./wf-$v --perf-stages 5 ../sqlite3.c st-$v.o -w > stages-$v.txt 2>&1
done
date -u +%FT%TZ > finished
