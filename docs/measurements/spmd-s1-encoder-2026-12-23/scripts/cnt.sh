#!/bin/bash
# cnt.sh PAD CORPUS...: user instructions, cycles and mispredicts, kernel cycles and page faults of one compile, 10 runs of each arm in turn
. "$HOME/buster-fast-bench/spmd-s1/corp.sh"; cd "$D" || exit 1; n=$1; shift
for c in "$@"; do for a in main head main head; do args_for $c $T/m.o
  (cd $RUNDIR && echo "$c p$n $a $(taskset -c 2 perf stat -r 5 -x, -e instructions:u,cycles:u,branch-misses:u,cycles:k,page-faults "$D/bin/$a-$n" "${ARGS[@]}" 2>&1 >/dev/null | awk -F, '{printf "%s %s ",$3,$1}')" >> "$D/raw/counters.txt")
done; done
