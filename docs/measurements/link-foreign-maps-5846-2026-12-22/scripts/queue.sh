#!/bin/bash
# Runs each "INPUT ROUNDS_1T ROUNDS_MT" given, one hold each.
cd ~/buster-fast-bench/5846-claude
echo $$ > queue.pid
for spec in "$@"; do
    set -- $spec
    echo "== $spec $(date -u +%H:%M:%S)"
    ./x.sh timeout -k 5 115 bash scripts/hold.sh $1 $2 $3
    status=$?
    echo "$spec exit $status $(date -u +%H:%M:%S)"
done
echo finished
