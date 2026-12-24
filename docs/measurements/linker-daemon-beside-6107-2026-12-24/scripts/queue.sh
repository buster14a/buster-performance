#!/bin/bash
# queue.sh: the holds, each taking the lock for itself
cd ~/buster-fast-bench/6107-claude; echo $$ > queue.pid
export EXCLUSIVE_OWNER=claude-6107 EXCLUSIVE_TITLE="buster-ld daemon: a link's other files and searches (#6107)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6107
hold() { local inputs=$1; shift; echo "== $inputs $* $(date -u +%H:%M:%S)"; INPUTS="$inputs" ~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash "$@"; s=$?; echo "$* exit $s $(date -u +%H:%M:%S)"; }
hold "synth_o hello thin" warm.sh a 1000 5
hold synth_o whole.sh a 60 150
hold hello whole.sh a-hello 1000 1000
hold "synth_o hello thin" warm.sh b 1000 5
hold synth_o whole.sh b 60 150
hold hello whole.sh b-hello 1000 1000
echo finished
