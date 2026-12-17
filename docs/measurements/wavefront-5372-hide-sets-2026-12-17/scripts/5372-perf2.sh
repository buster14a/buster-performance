#!/bin/sh
K=~/buster-fast-bench/4961-fable52/corpora
for x in $(ls $K/lua-src/*.c | grep -v "onelua"); do
  for t in base head; do
    B=/dev/shm/wf_gates_5372_$t/buster-wf-cc
    eval "$t=\$(taskset -c 2 perf stat -x, -r 2 -e instructions:u $B -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $x -o /dev/shm/5372-p.o 2>&1 >/dev/null | grep instructions | cut -d, -f1)"
  done
  echo "$(basename $x) $base $head $((head-base))"
done
rm -f /dev/shm/5372-p.o
