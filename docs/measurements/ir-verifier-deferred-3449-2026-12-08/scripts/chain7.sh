#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain7.status
./mk.sh e1 e1.patch
./tests.sh e1
$L timeout -k 5 420 ./gate.sh g7 9 base2 head e1
python3 gate_table.py g7 base2 head e1 > g7.md 2> g7.err
echo done > chain7.status
