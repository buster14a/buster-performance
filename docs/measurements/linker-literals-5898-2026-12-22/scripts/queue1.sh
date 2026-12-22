#!/bin/bash
# Runs each "INPUT ROUNDS HOLD" given by hold1.sh, one hold each, after the hold before it has ended.
cd ~/buster-fast-bench/5898-claude
for spec in "$@"; do
    read -r input one hold <<< "$spec"
    echo "== $spec $(date -u +%H:%M:%S)"
    scripts/x.sh timeout -k 5 118 bash scripts/hold1.sh $input $one $hold
    status=$?
    echo "$spec exit $status $(date -u +%H:%M:%S)"
done
echo finished
