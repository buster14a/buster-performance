#!/bin/bash
# hold.sh ORDER: one hold of the 9700X, 25 interleaved pairs of each program at one placement
cd "$(dirname "$0")" || exit 1; T=/dev/shm/claude-7223-rt; mkdir -p $T results
timeout 115 taskset -c 2 ./trial base head $1 25 $T mix1 main rad arithmetic calls closures strings tables > results/runs.$1.tsv 2> results/log.$1.txt; echo "exit $?" >> results/log.$1.txt; rm -rf $T
