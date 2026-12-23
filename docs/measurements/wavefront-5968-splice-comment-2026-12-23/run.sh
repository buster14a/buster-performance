#!/bin/bash
# run.sh PAD: one hold; the seven corpora, main/head/main-again, 4 fresh copies an arm.
cd ~/buster-fast-bench/5968-claude; o=$PWD/out
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5; cat /proc/loadavg
BUSTER_CAMPAIGN_DIRECTORY=$PWD BENCH_WAVEFRONT_MODE=compare BENCH_WAVEFRONT_REPS=${REPS:-11} BENCH_HEAD_BINARY=$o/head/p$1/x BENCH_BASE_BINARY=$o/base/p$1/x timeout 115 taskset -c 2 $o/wf_bench --corpora
echo "exit $?"; cat /proc/loadavg
