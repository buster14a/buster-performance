#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-4317 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain13.status
./mk.sh b0 b0.patch
./mk.sh r1 r1.patch
./tests.sh r1
$L timeout -k 5 420 ./gate.sh g11 9 b0 r1
python3 gate_table.py g11 b0 r1 > g11.md 2> g11.err
$L timeout -k 5 420 ./rows.sh w1 5 b0 r1
python3 rows_table.py w1/rows.txt b0 r1 > w1.md 2> w1.err
echo done > chain13.status
