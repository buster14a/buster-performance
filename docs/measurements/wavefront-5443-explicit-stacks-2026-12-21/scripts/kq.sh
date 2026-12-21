#!/usr/bin/env bash
W=$HOME/buster-fast-bench/5443-claude
while ! grep -q KPERF-DONE $W/kperf.log; do sleep 5; done
$W/kperf2.sh kperf2 > $W/kperf2.log 2>&1
