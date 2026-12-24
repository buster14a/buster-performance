#!/bin/bash
# counters.sh DIR NAME...: user instructions, cycles and mispredicts of the drivers DIR/NAME on two units, in turn, three times 10 runs each.
# corp.sh sets the units' arguments: ../spmd-s1-encoder-2026-12-23/scripts/corp.sh
. "$HOME/buster-fast-bench/spmd-s1/corp.sh"; D=${1:?}; shift
for u in sqlite lnk; do args_for $u /dev/shm/spmd-s1/st.o; for r in 1 2 3; do for a in "$@"; do
  taskset -c 2 perf stat -x, -r 10 -e instructions:u,cycles:u,branch-misses:u -o /dev/shm/spmd-s1/st.txt $D/$a "${ARGS[@]}" > /dev/null 2>&1 || echo FAIL
  echo "$u $a $(cut -d, -f1 /dev/shm/spmd-s1/st.txt | grep -v '#' | tr '\n' ' ')"
done; done; done | sort; rm -f /dev/shm/spmd-s1/st.o /dev/shm/spmd-s1/st.txt
