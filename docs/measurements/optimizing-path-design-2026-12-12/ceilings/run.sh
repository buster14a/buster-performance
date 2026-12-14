#!/bin/sh
# How the runs were made on benchpress: every run takes the machine's lock for itself and is pinned to CPU 2.
set -eu
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-4964-design
export EXCLUSIVE_TITLE="Design of buster#4964 (optimizing path): ceilings"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnuzeJ4BKzRe1HPXDyD
~/buster-fast-bench/exclusive.sh timeout 100 ./build.sh
mkdir -p runs
for run in 1 2 3; do
    for section in crc matmul reductions compact tables; do
        ~/buster-fast-bench/exclusive.sh timeout 120 taskset -c 2 build/ceilings2 $section > runs/$section$run.txt
    done
done
