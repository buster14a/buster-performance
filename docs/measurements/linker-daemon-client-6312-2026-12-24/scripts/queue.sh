#!/bin/bash
# queue.sh: the two holds
cd ~/buster-fast-bench/6312-claude
export EXCLUSIVE_OWNER=claude-6312 EXCLUSIVE_TITLE="buster-ld daemon: what a request has of its client (#6312)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6312
for h in c d; do
~/buster-fast-bench/exclusive.sh timeout -k 5 110 bash warm.sh $h 1000 4; echo "$h exit $? $(date -u +%H:%M:%S)"
done
echo finished
