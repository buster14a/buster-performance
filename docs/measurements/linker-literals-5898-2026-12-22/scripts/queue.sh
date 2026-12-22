#!/bin/bash
# Runs each "INPUT ROUNDS_1T ROUNDS_MT HOLD" given, one hold each, after the hold before it has ended.
cd ~/buster-fast-bench/5898-claude
echo $$ > queue.pid
for spec in "$@"; do
    read -r input one many hold <<< "$spec"
    echo "== $spec $(date -u +%H:%M:%S)"
    scripts/x.sh timeout -k 5 118 bash scripts/hold.sh $input $one $many $hold
    status=$?
    echo "$spec exit $status $(date -u +%H:%M:%S)"
done
echo finished
