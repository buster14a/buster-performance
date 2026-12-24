#!/bin/bash
# Instructions and cycles of one compile by each build of the two sweeps, in user space: main and head before and after the change to K-Match.
cd "$HOME/buster-fast-bench" || exit 1
old=$(ls -d claude-6106-opt2-sweep-*); new=$(ls -d claude-6106-opt3-sweep-*)
out=/dev/shm/claude-6106-count; mkdir -p $out
for u in sqlite3 shell; do
  src=$(find "$new/" -name $u.c | head -1); inc=$(dirname "$src")
  for r in 1 2; do for b in $old/base $old/head $new/base $new/head; do
    exe=$(echo $b/p0/buster-wf-*)
    printf '%s %s ' $u "$(echo $b | sed 's/-sweep-[0-9a-f]*//')"
    perf stat -x, -r 12 -e instructions:u,cycles:u,branch-misses:u taskset -c 2 $exe -O2 -w -I"$inc" -c "$src" -o $out/x.o 2>&1 | awk -F, '{printf "%s ", $1} END {print ""}'
  done; done
done; rm -rf $out
