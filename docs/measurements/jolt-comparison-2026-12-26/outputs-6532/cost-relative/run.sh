#!/bin/sh
# buster#6532: "main" is main, "ask" asks each input of a batch who it is, relative to its directory, before the first
# existing output is written over.
cd "$(dirname "$0")" || exit 1
mkdir -p raw
export BUSTER_CAMPAIGN_DIRECTORY="$HOME/buster-fast-bench/claude-6532-sweep-25d54cc15b532d8b"
export BENCH_BASE_BINARY="$PWD/main/buster-wf-cc" BENCH_HEAD_BINARY="$PWD/ask/buster-wf-cc"
export BENCH_WAVEFRONT_MODE=balanced BENCH_WAVEFRONT_COPIES=4 BENCH_WAVEFRONT_REPS=25 BENCH_WAVEFRONT_RAW="$PWD/raw"
export BENCH_WAVEFRONT_ONLY=ctest220,lua33
exec taskset -c 2 ./wf_bench --corpora
