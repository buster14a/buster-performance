#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-4317 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain17.status
./mk.sh r4 r4.patch
./tests.sh r4
$L env KINDS=abi SIZES="32 64 128" timeout -k 5 500 ./rows.sh w6 30 b0 r2 r3 r4
for v in r2 r3 r4; do python3 rows_table.py w6/rows.txt b0 $v > w6-$v.md 2> w6-$v.err; done
echo done > chain17.status
