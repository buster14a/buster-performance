#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh base -
./mk.sh skip skip.patch
$L timeout -k 5 300 ./gate.sh g0 5 base skip
python3 gate_table.py g0 base skip > g0.md 2> g0.err
echo done > chain0.status
