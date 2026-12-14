#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain8.status
./mk.sh e2 e2.patch
./mk.sh e3 e3.patch
./tests.sh e2
./tests.sh e3
$L timeout -k 5 420 ./gate.sh g8 9 base2 head e1 e2 e3
python3 gate_table.py g8 base2 head e1 e2 e3 > g8.md 2> g8.err
echo done > chain8.status
