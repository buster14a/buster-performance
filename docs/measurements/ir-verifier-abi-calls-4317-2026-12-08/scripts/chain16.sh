#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-4317 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain16.status
while [ ! -f chain15.status ]; do sleep 5; done
./mk.sh r3 r3.patch
./tests.sh r3
$L timeout -k 5 420 ./gate.sh g13 9 b0 r3
python3 gate_table.py g13 b0 r3 > g13.md 2> g13.err
$L env KINDS=abi timeout -k 5 420 ./rows.sh w5 15 b0 r3
python3 rows_table.py w5/rows.txt b0 r3 > w5.md 2> w5.err
echo done > chain16.status
