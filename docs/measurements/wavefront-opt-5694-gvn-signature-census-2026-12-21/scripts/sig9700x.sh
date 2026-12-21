#!/usr/bin/env bash
# buster#5694 (d): instructions, cycles and mispredicts per row of the signature pass, on the 9700X.
set -uo pipefail
W="$HOME/buster-fast-bench/5694-claude"
B="$W/census_znver5"
mkdir -p "$W/out9700x"
"$B" --dump "$W/dumps/lvm.wfir" > /dev/null || { echo "census tool does not run"; exit 1; }
for d in sqlite3 raddbg; do
  taskset -c 2 "$B" --dump "$W/dumps/$d.wfir" > "$W/out9700x/census_$d.txt"; echo "census $d exit $?"
  for run in 1 2 3; do
    for it in 20 60; do
      taskset -c 2 perf stat -x, -e cycles:u,instructions:u,branch-misses:u,branches:u -o "$W/out9700x/perf_${d}_i${it}_run${run}.csv" \
        "$B" --dump "$W/dumps/$d.wfir" --sig-only --iters $it > "$W/out9700x/plain_${d}_i${it}_run${run}.txt"
      echo "$d iters $it run $run exit $?"
    done
  done
done
echo "sig9700x done"
