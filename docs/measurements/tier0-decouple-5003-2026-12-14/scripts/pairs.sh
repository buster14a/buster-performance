#!/bin/bash
# pairs.sh MODE D SQLITE: 15 rounds of both arms, the order alternating, pinned to CPU 2; perf's user counters.
mode=$1; D=$2; sqlite=$3
case $mode in
  full) flags="--no-tape --lanes 1 -c" ;;
  tape) flags="-c" ;;
esac
for i in $(seq 1 15); do
  if [ $((i % 2)) -eq 1 ]; then arms="base head"; else arms="head base"; fi
  for arm in $arms; do
    r=$(taskset -c 2 perf stat -x, -e cycles:u,instructions:u,task-clock -- $D/$arm/build/compiler $flags $sqlite/sqlite3.c -o $D/out/objects/sqlite3-$mode-$arm.o 2>&1 >/dev/null | awk -F, '{printf "%s\t", $1}')
    printf '%s\t%s\t%s\t%s\n' $mode $i $arm "$r"
  done
done
