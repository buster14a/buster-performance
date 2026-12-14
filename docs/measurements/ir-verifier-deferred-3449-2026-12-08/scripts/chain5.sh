#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
while [ ! -f chain4.status ]; do sleep 5; done
./mk.sh c1 c1.patch
./tests.sh c1
$L timeout -k 5 300 ./gate.sh g5 5 base c1
python3 gate_table.py g5 base c1 > g5.md 2> g5.err
echo done > chain5.status
