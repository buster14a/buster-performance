#!/bin/bash
# queue5.sh: every hold, on the final head
cd ~/buster-fast-bench/6107-claude; echo $$ > queue.pid
export EXCLUSIVE_OWNER=claude-6107 EXCLUSIVE_TITLE="buster-ld daemon: a link's other files and searches (#6107)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6107
hold() { local inputs=$1; shift; echo "== $inputs $* $(date -u +%H:%M:%S)"; INPUTS="$inputs" ~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash "$@"; s=$?; echo "$* exit $s $(date -u +%H:%M:%S)"; }
for h in a b; do
hold "synth_o hello thin synthcpp_o" warm.sh $h 1000 4
hold synth_o whole.sh $h 60 150
hold hello whole.sh $h-hello 1000 1000
hold synthcpp_o whole.sh $h-cpp 80 200
done
~/buster-fast-bench/exclusive.sh timeout -k 5 100 ./test-daemon ./head clang > results/test-daemon.txt 2>&1; echo "test-daemon exit $?" >> results/test-daemon.txt
echo finished
