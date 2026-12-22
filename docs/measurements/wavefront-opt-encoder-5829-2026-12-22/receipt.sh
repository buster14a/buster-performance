#!/bin/bash
# Receipt for #5902: wf_opt_enc_test's encoder and relaxation over B2's stream for sqlite3.wfir. One hold, about 10 s.
set -e
BIN=./enc_5902; IN=sqlite3_5902.wfir; N=1000; CPU=2
echo "host: $(hostname), $(uname -r), $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2)"
echo "governor: $(cat /sys/devices/system/cpu/cpu$CPU/cpufreq/scaling_governor 2>/dev/null)"
sha256sum $BIN $IN
$BIN --dump $IN --iters 1 | head -3
for r in 1 2 3 4 5; do
  for i in $N 0; do
    printf 'round %d iters %d: ' $r $i
    taskset -c $CPU perf stat -x, -e cycles:u,instructions:u,branch-misses:u $BIN --dump $IN --quiet --iters $i 2>&1 >/dev/null | grep ':u' | cut -d, -f1,3 | tr '\n' ' '
    echo
  done
done
