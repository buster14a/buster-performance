#!/bin/bash
# ab.sh NAME...: each build's user instructions and cycles on sqlite3.c (perf stat, 5 runs of 31 compiles), two rounds.
cd "$(dirname "$0")"
for round in 1 2; do
  for name in "$@"; do
    echo "== $name round $round: $(perf stat -r 5 -e instructions:u,cycles:u ./run.sh $name --repeat 31 2>&1 | grep -E "instructions|cycles" | awk '{printf "%s %s  ", $1, $2}')"
  done
done
