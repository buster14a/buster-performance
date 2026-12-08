#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain9.status
./mk.sh e4 e4.patch
./tests.sh e4
$L timeout -k 5 420 ./gate.sh g9 11 base2 head e3 e4
python3 gate_table.py g9 base2 head e3 e4 > g9.md 2> g9.err
echo done > chain9.status
