#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-4317 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain14.status
./mk.sh r2 r2.patch
./tests.sh r2
$L timeout -k 5 420 ./gate.sh g12 9 b0 r2
python3 gate_table.py g12 b0 r2 > g12.md 2> g12.err
$L timeout -k 5 420 ./rows.sh w2 5 b0 r2
python3 rows_table.py w2/rows.txt b0 r2 > w2.md 2> w2.err
$L env KINDS=abi timeout -k 5 420 ./rows.sh w3 15 b0 r2
python3 rows_table.py w3/rows.txt b0 r2 > w3.md 2> w3.err
echo done > chain14.status
