#!/bin/bash
# enc.sh: user cycles of the encoder alone, warm: what 1,000 more passes over a stream cost, five times an arm, in turn
. "$HOME/buster-fast-bench/spmd-s1/corp.sh"; cd "$D" || exit 1; mkdir -p raw
cyc() { taskset -c 2 perf stat -x, -e cycles:u,instructions:u "$@" 2>&1 >/dev/null | awk -F, '{printf "%s ",$1}'; }
for r in 1 2 3 4 5; do for a in enc-main enc-after enc-head; do
  echo "$r $a scalar $(cyc ./$a --dump sqlite3.wfir --iters 100 --quiet) $(cyc ./$a --dump sqlite3.wfir --iters 1100 --quiet)" >> raw/enc.txt
done; echo "$r enc-head vectors $(cyc ./enc-head --vectors --iters 100 --quiet) $(cyc ./enc-head --vectors --iters 1100 --quiet)" >> raw/enc.txt; done
