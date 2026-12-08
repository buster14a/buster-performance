#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain10.status
./mk.sh final final.patch
./mkc.sh final final.patch
./tests.sh final
$L timeout -k 5 420 ./gate.sh g10 15 base2 final
python3 gate_table.py g10 base2 final > g10.md 2> g10.err
$L timeout -k 5 300 ./objects.sh o10 base2 final cfinal
echo done > chain10.status
