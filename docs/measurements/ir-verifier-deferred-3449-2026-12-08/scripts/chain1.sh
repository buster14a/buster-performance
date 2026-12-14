#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
while [ ! -f chain0.status ]; do sleep 5; done
for v in s0 s1 s2; do ./mk.sh $v $v.patch; done
./tests.sh s2
$L timeout -k 5 420 ./gate.sh g1 5 base skip s0 s1 s2
python3 gate_table.py g1 base skip s0 s1 s2 > g1.md 2> g1.err
echo done > chain1.status
