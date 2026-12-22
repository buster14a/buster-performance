#!/bin/bash
# After queue4.sh is done, runs each "INPUT ROUNDS_1T ROUNDS_MT HOLD" given, one hold each.
cd ~/buster-fast-bench/5897-claude
while kill -0 "$1" 2> /dev/null; do sleep 3; done
echo $$ > queue6.pid; shift
for spec in "$@"; do
    read -r input one many hold <<< "$spec"
    echo "== $spec $(date -u +%H:%M:%S)"
    scripts/x.sh timeout -k 5 118 bash scripts/hold6.sh $input $one $many $hold
    status=$?
    echo "$spec exit $status $(date -u +%H:%M:%S)"
done
echo finished
