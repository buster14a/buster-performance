#!/bin/sh
# How the runs were made on benchpress: every run takes the machine's lock for itself and is pinned to CPU 2.
set -eu
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-4964-review
export EXCLUSIVE_TITLE="Review of buster#4964 (Wavefront-Opt design)"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnuzeJ4BKzRe1HPXDyD
~/buster-fast-bench/exclusive.sh timeout 100 ./build.sh
mkdir -p runs
for run in 1 2 3 4 5 6 7 8 9; do
    ~/buster-fast-bench/exclusive.sh timeout 80 taskset -c 2 build/ceilings > runs/run$run.txt
done
python3 summarize_runs.py runs/run*.txt > summary.txt
~/buster-fast-bench/exclusive.sh timeout 60 sh -c 'taskset -c 2 build/prefix2; taskset -c 2 build/prefix2' > prefix2.txt
~/buster-fast-bench/exclusive.sh timeout 60 build/guard > guard.txt
