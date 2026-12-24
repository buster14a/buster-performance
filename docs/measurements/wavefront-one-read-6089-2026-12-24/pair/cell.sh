#!/bin/bash
# cell.sh PAD CORPUS: one cell as wf_bench --sweep times it: main, head, head, main, 4 fresh copies a build, 25 rounds, CPU 2
cd "$(dirname "$0")" || exit 1; here=$PWD; pad=$1; corpus=$2; part=$here/raw/p$pad-$corpus; mkdir -p "$part"
export BUSTER_CAMPAIGN_DIRECTORY=$here BENCH_BASE_BINARY=$here/base/p$pad/x BENCH_HEAD_BINARY=$here/head/p$pad/x BENCH_WAVEFRONT_MODE=balanced
export BENCH_WAVEFRONT_COPIES=4 BENCH_WAVEFRONT_REPS=25 BENCH_WAVEFRONT_ONLY=$corpus BENCH_WAVEFRONT_FLAGS=-O2 BENCH_WAVEFRONT_RAW=$part
taskset -c 2 ./wf_bench --corpora > "$part.txt" 2>&1; echo "cell exit $?" >> "$part.txt"
