#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain6.status
./setup.sh 3a7ab4d493531cffe371daac720395c8894b04f6
[ "$(cat setup.status)" = ok ] || { echo "setup failed" > chain6.status; exit 1; }
./mk.sh base2 -
./mk.sh head head.patch
./mkc.sh head head.patch
./tests.sh head
$L timeout -k 5 420 ./gate.sh g6 15 base2 head
python3 gate_table.py g6 base2 head > g6.md 2> g6.err
$L timeout -k 5 300 ./objects.sh o6 base2 head chead
echo done > chain6.status
