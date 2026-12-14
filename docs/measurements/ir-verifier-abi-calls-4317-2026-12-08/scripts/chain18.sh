#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-4317 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain18.status
$L timeout -k 5 420 ./gate.sh g14 9 b0 r4
python3 gate_table.py g14 b0 r4 > g14.md 2> g14.err
$L env KINDS=abi timeout -k 5 420 ./rows.sh w7 15 b0 r4
python3 rows_table.py w7/rows.txt b0 r4 > w7.md 2> w7.err
./mkshift.sh b0 b0.patch 64 128 192
./mkshift.sh r4 r4.patch 64 128 192
$L env KINDS=abi SIZES="32 64" timeout -k 5 500 ./rows.sh w8 15 b0 r4 b0s64 r4s64 b0s128 r4s128 b0s192 r4s192
echo done > chain18.status
