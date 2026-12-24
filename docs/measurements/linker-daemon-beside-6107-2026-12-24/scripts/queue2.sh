#!/bin/bash
# queue2.sh: the C++ objects' holds, once queue.sh is through
cd ~/buster-fast-bench/6107-claude; while [ -d /proc/$(cat queue.pid) ]; do sleep 2; done; echo $$ > queue2.pid
export EXCLUSIVE_OWNER=claude-6107 EXCLUSIVE_TITLE="buster-ld daemon: a link's other files and searches (#6107)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6107
hold() { local inputs=$1; shift; echo "== $inputs $* $(date -u +%H:%M:%S)"; INPUTS="$inputs" ~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash "$@"; s=$?; echo "$* exit $s $(date -u +%H:%M:%S)"; }
for h in a b; do hold synthcpp_o warm.sh $h-cpp 1000 5; hold synthcpp_o whole.sh $h-cpp 80 200; done
echo finished
