#!/bin/bash
# One paired hold: base, head, head, base a round, one output file, one lane on CPU 2, then the default lanes.
cd "$(dirname "$0")"
O=/dev/shm/claude-6309-out
one() { # arm input lanes
  local a=(-shared big.o) l=(); [ $2 = small ] && a=(-static small.o); [ $3 = 1 ] && l=(--lanes 1)
  local pin=(); [ $3 = 1 ] && pin=(taskset -c 2)
  "${pin[@]}" perf stat -x, -e instructions:u,cycles:u,duration_time ./$1-ld "${a[@]}" "${l[@]}" -o $O 2>p.txt || { echo "FAILED $*"; exit 1; }
  echo "$2 $3 $1 $(awk -F, '{printf "%s ",$1}' p.txt)"
}
for i in small big; do for l in 1 0; do for a in base head; do one $a $i $l >/dev/null; done; for r in $(seq 1 60); do for a in base head head base; do one $a $i $l; done; done; done; done
rm -f $O p.txt
