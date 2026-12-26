#!/bin/sh
# What it costs a batch to ask for the identity of every input as its first output is written over an older one:
# "head" is buster#6532, "always" the same with that question unconditional.
cd "$(dirname "$0")" || exit 1
mkdir -p raw
export BUSTER_CAMPAIGN_DIRECTORY="$HOME/buster-fast-bench/claude-frames-sweep-e18bb3d16cf16808"
export BENCH_BASE_BINARY="$PWD/head/buster-wf-cc" BENCH_HEAD_BINARY="$PWD/always/buster-wf-cc"
export BENCH_WAVEFRONT_MODE=balanced BENCH_WAVEFRONT_COPIES=4 BENCH_WAVEFRONT_REPS=25 BENCH_WAVEFRONT_RAW="$PWD/raw"
export BENCH_WAVEFRONT_ONLY=ctest220,lua33,musl1336
exec taskset -c 2 ./wf_bench --corpora
