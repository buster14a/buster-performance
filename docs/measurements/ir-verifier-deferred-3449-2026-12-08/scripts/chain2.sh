#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh s3 s3.patch
./tests.sh s3
$L timeout -k 5 420 ./gate.sh g2 5 base s1 s3
python3 gate_table.py g2 base s1 s3 > g2.md 2> g2.err
echo done > chain2.status
