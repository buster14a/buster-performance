#!/bin/bash
# periodic.sh BUILD FILE...: the tape harness BUILD on each preprocessed FILE (no options), 10 whole processes on
# CPU 2 with counters, twice in turn; then a profile by stage of the last two files. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
build=$1; shift
for round in 1 2; do
  for f in "$@"; do
    echo "== $(basename $f) round $round"
    taskset -c 2 perf stat -r 10 -e cycles:u,instructions:u,branch-misses:u,cycles:k bin/tape-$build $f -o /dev/shm/3743-periodic.o 2>&1 | grep -E "cycles:u|instructions:u|branch-misses|cycles:k|elapsed" | cut -c1-70
  done
done
for f in "$@"; do
  echo "== $(basename $f): the profile by stage"
  perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-periodic.data taskset -c 2 bin/tape-$build $f --repeat 20 -o /dev/shm/3743-periodic.o > /dev/null 2>&1
  perf report -i /dev/shm/3743-periodic.data --no-children --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | awk '{ p = $1; sub("%", "", p); f = $NF; if (f ~ /^front_/ || f ~ /^tape_intern/ || f ~ /^tape_ident/ || f == "tape_refill" || f == "tape_cc_refill") { a += p } else if (f ~ /^tape_/) { b += p } else { c += p; } } END { printf "front %.2f%%  generator %.2f%%  other %.2f%%\n", a, b, c }'
done
rm -f /dev/shm/3743-periodic.data /dev/shm/3743-periodic.o
