#!/bin/bash
# cells.sh ONLY ARM_BASE ARM_HEAD PADS...: wf_bench --corpora in pairs, one after another
cd "$(dirname "$0")"; only=$1 b=$2 h=$3; shift 3
export BUSTER_CAMPAIGN_DIRECTORY=$HOME/buster-fast-bench/claude-6202-t4-sweep-90f2c013c911bc4c BENCH_WAVEFRONT_ONLY=$only BENCH_WAVEFRONT_COPIES=4 BENCH_WAVEFRONT_REPS=25 BENCH_WAVEFRONT_MODE=balanced
for p in "$@"; do echo "== p$p"; BENCH_BASE_BINARY=$PWD/d/$b-p$p/buster-cc BENCH_HEAD_BINARY=$PWD/d/$h-p$p/buster-cc taskset -c 3 ./wf_bench --corpora 2>&1; done
