#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh s5 s5.patch
./tests.sh s5
$L timeout -k 5 420 ./gate.sh g4 5 base s3 s4 s5
python3 gate_table.py g4 base s3 s4 s5 > g4.md 2> g4.err
echo done > chain4.status
