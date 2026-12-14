#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
while [ ! -f chain2.status ]; do sleep 5; done
./mk.sh s4 s4.patch
./tests.sh s4
$L timeout -k 5 420 ./gate.sh g3 5 base s1 s3 s4
python3 gate_table.py g3 base s1 s3 s4 > g3.md 2> g3.err
echo done > chain3.status
