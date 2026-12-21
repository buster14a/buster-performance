#!/usr/bin/env bash
set -uo pipefail
W="$HOME/buster-fast-bench/5692-regate"
cd "$W" || exit 1
./b2_plain_znver5 --dump raddbg.wfir --kernel live --iters 1 >/dev/null || { echo "plain failed"; exit 1; }
./b2_census_znver5 --dump raddbg.wfir --kernel live --iters 1 >/dev/null || { echo "census failed"; exit 1; }
./tsc_static > tsc_hz.txt
for d in raddbg sqlite3; do
  for r in 1 2 3; do
    taskset -c 2 ./b2_census_znver5 --dump $d.wfir --kernel live --iters 20 | grep -v CENSUS_BIG > tsc_${d}_run$r.txt; echo "census $d $r exit ${PIPESTATUS[0]}"
  done
  for r in 1 2 3; do
    for n in 20 40; do
      taskset -c 2 perf stat -x, -e cycles:u,instructions:u,branch-misses:u -o perf_${d}_i${n}_run$r.csv ./b2_plain_znver5 --dump $d.wfir --kernel live --iters $n > plain_${d}_i${n}_run$r.txt; echo "plain $d $n $r exit $?"
    done
  done
done
sha256sum b2_census_znver5 b2_plain_znver5 raddbg.wfir sqlite3.wfir
echo "regate done"
