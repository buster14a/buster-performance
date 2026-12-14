#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-4317 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain19.status
./mk.sh r5 r5.patch
./tests.sh r5
./mk.sh r6 r6.patch
./tests.sh r6
$L env KINDS=abi SIZES="32 64 128" timeout -k 5 500 ./rows.sh w9 30 b0 r3 r5 r6
for v in r3 r5 r6; do python3 rows_table.py w9/rows.txt b0 $v > w9-$v.md 2> w9-$v.err; done
$L timeout -k 5 500 ./gate.sh g15 7 b0 r5 r6
python3 gate_table.py g15 b0 r5 r6 > g15.md 2> g15.err
$L env KINDS=abi timeout -k 5 500 ./rows.sh w10 11 b0 r5 r6
for v in r5 r6; do python3 rows_table.py w10/rows.txt b0 $v > w10-$v.md 2> w10-$v.err; done
echo done > chain19.status
